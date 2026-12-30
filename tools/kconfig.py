"""Pure-Python Kconfig parser and sdkconfig/sdkconfig.mk generator.

No external dependencies. Supports the Kconfig subset commonly used for
embedded SDK configuration:
  - mainmenu, menu/endmenu, source, rsource, if/endif, comment
  - config (bool, int, hex, string), prompt, default, depends on, range, help
  - choice/endchoice (single-selection bool group)
  - expressions: y, n, symbols, strings, numbers, !, =, !=, &&, ||, (...)
"""
from dataclasses import dataclass, field
import os
import re


class KconfigError(Exception):
    """Raised when a Kconfig file has invalid syntax or cannot be loaded."""


# ------------------------------------------------------------------ data model
@dataclass
class Symbol:
    name: str
    kind: str = "bool"  # "bool" | "int" | "hex" | "string"
    prompt: str = ""
    defaults: list = field(default_factory=list)   # list[(expr_str, val_raw)]
    depends: list = field(default_factory=list)    # list[expr_str]
    ranges: list = field(default_factory=list)     # list[(lo_raw, hi_raw, expr_str)]
    help_text: str = ""
    choice: object = None
    source_file: str = ""
    source_line: int = 0


@dataclass
class Choice:
    name: str = ""
    prompt: str = ""
    defaults: list = field(default_factory=list)
    depends: list = field(default_factory=list)
    help_text: str = ""
    symbols: list = field(default_factory=list)


@dataclass
class Menu:
    title: str
    depends: list = field(default_factory=list)
    items: list = field(default_factory=list)  # Symbol | Menu | Choice | Comment


@dataclass
class Comment:
    text: str
    depends: list = field(default_factory=list)


@dataclass
class KconfigTree:
    title: str
    root: Menu
    symbols: dict = field(default_factory=dict)  # name -> Symbol
    order: list = field(default_factory=list)    # list[Symbol] in declaration order


# -------------------------------------------------------- expression evaluator
_TOKEN_RE = re.compile(
    r"""
    \s*(?:
        (?P<OP>&&|\|\||!=|[!()=])
      | (?P<STR>"(?:\\.|[^"\\])*")
      | (?P<HEX>0[xX][0-9a-fA-F]+)
      | (?P<INT>-?[0-9]+)
      | (?P<ID>[A-Za-z_][A-Za-z0-9_]*)
    )
    """,
    re.VERBOSE,
)


def _tokenize(expr):
    tokens = []
    pos = 0
    length = len(expr)
    while pos < length:
        if expr[pos].isspace():
            pos += 1
            continue
        m = _TOKEN_RE.match(expr, pos)
        if not m:
            raise KconfigError(f"Invalid token in expression {expr!r} near {expr[pos:]!r}")
        pos = m.end()
        kind = m.lastgroup
        val = m.group(kind)
        tokens.append((kind, val))
    return tokens


def _unescape_str(s):
    if len(s) >= 2 and s[0] == '"' and s[-1] == '"':
        inner = s[1:-1]
        return inner.replace(r"\"", '"').replace(r"\\", "\\")
    return s


def _escape_str(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')


def _to_bool(val):
    if isinstance(val, bool):
        return val
    if isinstance(val, int):
        return val != 0
    if isinstance(val, str):
        return val not in ("", "n", "N", "0")
    return bool(val)


def _eq(a, b):
    if isinstance(a, bool) or isinstance(b, bool):
        return _to_bool(a) == _to_bool(b)
    if isinstance(a, int) and isinstance(b, int):
        return a == b
    return str(a) == str(b)


class _ExprParser:
    def __init__(self, tokens, env):
        self.tokens = tokens
        self.pos = 0
        self.env = env

    def peek(self):
        return self.tokens[self.pos] if self.pos < len(self.tokens) else None

    def consume(self, expected=None):
        tok = self.peek()
        if tok is None:
            raise KconfigError("Unexpected end of expression")
        if expected is not None and tok[1] != expected:
            raise KconfigError(f"Expected {expected!r}, got {tok[1]!r}")
        self.pos += 1
        return tok

    def parse(self):
        if not self.tokens:
            return True
        val = self.parse_or()
        if self.peek() is not None:
            raise KconfigError(f"Unexpected token {self.peek()[1]!r} in expression")
        return val

    def parse_or(self):
        left = self.parse_and()
        while self.peek() and self.peek()[1] == "||":
            self.consume("||")
            right = self.parse_and()
            left = _to_bool(left) or _to_bool(right)
        return left

    def parse_and(self):
        left = self.parse_not()
        while self.peek() and self.peek()[1] == "&&":
            self.consume("&&")
            right = self.parse_not()
            left = _to_bool(left) and _to_bool(right)
        return left

    def parse_not(self):
        if self.peek() and self.peek()[1] == "!":
            self.consume("!")
            return not _to_bool(self.parse_not())
        return self.parse_cmp()

    def parse_cmp(self):
        left = self.parse_atom()
        tok = self.peek()
        if tok and tok[1] in ("=", "!="):
            op = self.consume()[1]
            right = self.parse_atom()
            res = _eq(left, right)
            return res if op == "=" else not res
        return left

    def parse_atom(self):
        tok = self.consume()
        kind, val = tok
        if kind == "OP" and val == "(":
            inner = self.parse_or()
            self.consume(")")
            return inner
        if kind == "STR":
            return _unescape_str(val)
        if kind == "HEX":
            return int(val, 16)
        if kind == "INT":
            return int(val, 10)
        if kind == "ID":
            if val == "y":
                return True
            if val == "n":
                return False
            return self.env.get(val, False)
        raise KconfigError(f"Unexpected token {val!r} in expression")


def eval_expr(expr, values):
    """Evaluate a Kconfig boolean/comparison expression against symbol values."""
    if not expr or not expr.strip():
        return True
    tokens = _tokenize(expr)
    return _to_bool(_ExprParser(tokens, values).parse())


# --------------------------------------------------------------- Kconfig parser
_ATTR_RE = re.compile(r"^(bool|int|hex|string|prompt|default|depends\s+on|range|help)\b(.*)$")
_QUOTED_OPT_RE = re.compile(r'^"((?:\\.|[^"\\])*)"(?:\s+if\s+(.+))?$')
_VAL_IF_RE = re.compile(r'^(?P<val>"(?:\\.|[^"\\])*"|\S+)(?:\s+if\s+(?P<cond>.+))?$')
_RANGE_RE = re.compile(r"^(?P<lo>\S+)\s+(?P<hi>\S+)(?:\s+if\s+(?P<cond>.+))?$")


def _strip_comment(line):
    in_str = False
    escaped = False
    for i, ch in enumerate(line):
        if escaped:
            escaped = False
            continue
        if ch == "\\" and in_str:
            escaped = True
            continue
        if ch == '"':
            in_str = not in_str
            continue
        if ch == "#" and not in_str:
            return line[:i]
    return line


def _extract_quoted(text, ctx):
    text = text.strip()
    m = _QUOTED_OPT_RE.match(text)
    if not m:
        raise KconfigError(f"{ctx}: expected quoted string, got {text!r}")
    return _unescape_str(f'"{m.group(1)}"'), (m.group(2) or "").strip()


def _parse_int_raw(raw):
    raw = raw.strip()
    if raw.lower().startswith("0x"):
        return int(raw, 16)
    return int(raw, 10)


class _Parser:
    def __init__(self, root_dir):
        self.root_dir = os.path.abspath(root_dir)
        self.title = "SDK Configuration"
        self.root = Menu(title=self.title)
        self.symbols = {}
        self.order = []
        self._stack = []  # [("menu", Menu) | ("if", expr) | ("choice", Choice)]
        self._seen_files = set()

    def _current_menu(self):
        for kind, obj in reversed(self._stack):
            if kind == "menu":
                return obj
        return self.root

    def _current_choice(self):
        for kind, obj in reversed(self._stack):
            if kind == "choice":
                return obj
        return None

    def _inherited_depends(self):
        deps = []
        for kind, obj in self._stack:
            if kind == "if":
                deps.append(obj)
            elif kind == "menu":
                deps.extend(obj.depends)
            elif kind == "choice":
                deps.extend(obj.depends)
        return deps

    def _collect_help(self, lines, start_idx):
        """Consume an indented help block starting at start_idx."""
        help_lines = []
        base_indent = None
        idx = start_idx
        while idx < len(lines):
            raw = lines[idx].expandtabs(8)
            stripped = raw.strip()
            if not stripped:
                help_lines.append("")
                idx += 1
                continue
            indent = len(raw) - len(raw.lstrip(" "))
            if base_indent is None:
                if indent == 0:
                    break
                base_indent = indent
            elif indent < base_indent:
                break
            help_lines.append(raw[base_indent:].rstrip())
            idx += 1
        while help_lines and help_lines[-1] == "":
            help_lines.pop()
        return "\n".join(help_lines), idx

    def _apply_attr(self, target, kw, rest, lines, idx, ctx):
        if kw in ("bool", "int", "hex", "string"):
            if not isinstance(target, Symbol):
                raise KconfigError(f"{ctx}: '{kw}' is only valid inside 'config'")
            target.kind = kw
            rest = rest.strip()
            if rest:
                prompt, cond = _extract_quoted(rest, ctx)
                target.prompt = prompt
                if cond:
                    target.depends.append(cond)
            return idx
        if kw == "prompt":
            prompt, cond = _extract_quoted(rest, ctx)
            target.prompt = prompt
            if cond:
                target.depends.append(cond)
            return idx
        if kw == "default":
            m = _VAL_IF_RE.match(rest.strip())
            if not m:
                raise KconfigError(f"{ctx}: invalid default {rest!r}")
            target.defaults.append(((m.group("cond") or "").strip(), m.group("val")))
            return idx
        if kw.startswith("depends"):
            cond = rest.strip()
            if not cond:
                raise KconfigError(f"{ctx}: empty 'depends on'")
            target.depends.append(cond)
            return idx
        if kw == "range":
            if not isinstance(target, Symbol):
                raise KconfigError(f"{ctx}: 'range' is only valid inside 'config'")
            m = _RANGE_RE.match(rest.strip())
            if not m:
                raise KconfigError(f"{ctx}: invalid range {rest!r}")
            target.ranges.append((m.group("lo"), m.group("hi"), (m.group("cond") or "").strip()))
            return idx
        if kw == "help":
            text, next_idx = self._collect_help(lines, idx)
            target.help_text = text
            return next_idx
        return idx

    def parse_file(self, path):
        abs_path = os.path.abspath(path)
        if abs_path in self._seen_files:
            raise KconfigError(f"Circular source detected: {abs_path}")
        if not os.path.exists(abs_path):
            raise KconfigError(f"Kconfig file not found: {abs_path}")

        self._seen_files.add(abs_path)
        try:
            with open(abs_path) as f:
                lines = f.read().splitlines()

            idx = 0
            cur_obj = None  # Symbol | Choice | Menu (for menu-level depends on) | Comment
            while idx < len(lines):
                line_no = idx + 1
                raw = lines[idx]
                idx += 1
                ctx = f"{os.path.relpath(abs_path, self.root_dir)}:{line_no}"

                cleaned = _strip_comment(raw)
                stripped = cleaned.strip()
                if not stripped:
                    continue

                is_indented = len(cleaned) > 0 and cleaned[0].isspace()

                # Attributes belonging to the active config/choice/menu/comment
                if is_indented and cur_obj is not None:
                    m_attr = _ATTR_RE.match(stripped)
                    if m_attr:
                        kw = re.sub(r"\s+", " ", m_attr.group(1))
                        idx = self._apply_attr(cur_obj, kw, m_attr.group(2), lines, idx, ctx)
                        continue
                    raise KconfigError(f"{ctx}: unrecognized attribute {stripped!r}")

                # Top-level / block statements
                if stripped.startswith("mainmenu "):
                    title, _ = _extract_quoted(stripped[len("mainmenu "):], ctx)
                    self.title = title
                    self.root.title = title
                    cur_obj = None
                    continue

                if stripped.startswith("source ") or stripped.startswith("rsource "):
                    is_rel = stripped.startswith("rsource ")
                    kw_len = len("rsource ") if is_rel else len("source ")
                    src_rel, _ = _extract_quoted(stripped[kw_len:], ctx)
                    base = os.path.dirname(abs_path) if is_rel else self.root_dir
                    self.parse_file(os.path.join(base, src_rel))
                    cur_obj = None
                    continue

                if stripped.startswith("menu "):
                    title, _ = _extract_quoted(stripped[len("menu "):], ctx)
                    menu = Menu(title=title, depends=self._inherited_depends())
                    self._current_menu().items.append(menu)
                    self._stack.append(("menu", menu))
                    cur_obj = menu
                    continue

                if stripped == "endmenu":
                    if not self._stack or self._stack[-1][0] != "menu":
                        raise KconfigError(f"{ctx}: unexpected 'endmenu'")
                    self._stack.pop()
                    cur_obj = None
                    continue

                if stripped.startswith("if "):
                    expr = stripped[len("if "):].strip()
                    if not expr:
                        raise KconfigError(f"{ctx}: empty 'if' expression")
                    self._stack.append(("if", expr))
                    cur_obj = None
                    continue

                if stripped == "endif":
                    if not self._stack or self._stack[-1][0] != "if":
                        raise KconfigError(f"{ctx}: unexpected 'endif'")
                    self._stack.pop()
                    cur_obj = None
                    continue

                if stripped == "choice" or stripped.startswith("choice "):
                    name = stripped[len("choice"):].strip()
                    choice = Choice(name=name, depends=self._inherited_depends())
                    self._current_menu().items.append(choice)
                    self._stack.append(("choice", choice))
                    cur_obj = choice
                    continue

                if stripped == "endchoice":
                    if not self._stack or self._stack[-1][0] != "choice":
                        raise KconfigError(f"{ctx}: unexpected 'endchoice'")
                    self._stack.pop()
                    cur_obj = None
                    continue

                if stripped.startswith("comment "):
                    text, _ = _extract_quoted(stripped[len("comment "):], ctx)
                    comment = Comment(text=text, depends=self._inherited_depends())
                    self._current_menu().items.append(comment)
                    cur_obj = comment
                    continue

                if stripped.startswith("config "):
                    name = stripped[len("config "):].strip()
                    if not re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", name):
                        raise KconfigError(f"{ctx}: invalid symbol name {name!r}")
                    if name in self.symbols:
                        raise KconfigError(f"{ctx}: duplicate config symbol {name!r}")
                    choice = self._current_choice()
                    sym = Symbol(
                        name=name,
                        depends=self._inherited_depends(),
                        choice=choice,
                        source_file=os.path.relpath(abs_path, self.root_dir),
                        source_line=line_no,
                    )
                    self.symbols[name] = sym
                    self.order.append(sym)
                    if choice is not None:
                        choice.symbols.append(sym)
                    else:
                        self._current_menu().items.append(sym)
                    cur_obj = sym
                    continue

                # Non-indented attribute fallback (e.g. depends on right under menu/config)
                m_attr = _ATTR_RE.match(stripped)
                if m_attr and cur_obj is not None:
                    kw = re.sub(r"\s+", " ", m_attr.group(1))
                    idx = self._apply_attr(cur_obj, kw, m_attr.group(2), lines, idx, ctx)
                    continue

                raise KconfigError(f"{ctx}: unrecognized statement {stripped!r}")
        finally:
            self._seen_files.remove(abs_path)


def load_kconfig(entry_path, root_dir=None):
    """Parse Kconfig entry file and all sourced files into a KconfigTree."""
    if root_dir is None:
        root_dir = os.path.dirname(os.path.abspath(entry_path))
    parser = _Parser(root_dir)
    parser.parse_file(entry_path)
    if parser._stack:
        kind = parser._stack[-1][0]
        raise KconfigError(f"Unclosed '{kind}' block at end of Kconfig")
    return KconfigTree(
        title=parser.title,
        root=parser.root,
        symbols=parser.symbols,
        order=parser.order,
    )


# ------------------------------------------------------- values & sdkconfig I/O
_SDKCONFIG_SET_RE = re.compile(r"^CONFIG_([A-Za-z_][A-Za-z0-9_]*)=(.*)$")
_SDKCONFIG_UNSET_RE = re.compile(r"^#\s*CONFIG_([A-Za-z_][A-Za-z0-9_]*)\s+is not set\s*$")


def _coerce_raw(kind, raw):
    raw = raw.strip()
    if kind == "bool":
        return raw in ("y", "Y", "1", "true", "True")
    if kind == "int":
        return int(raw, 0)
    if kind == "hex":
        return int(raw, 16)
    if kind == "string":
        return _unescape_str(raw) if raw.startswith('"') else raw
    return raw


def zero_default(sym):
    if sym.kind == "bool":
        return False
    if sym.kind in ("int", "hex"):
        return 0
    return ""


def get_default(sym, values=None):
    """Resolve the active default value for a symbol."""
    env = values or {}
    for cond, raw in sym.defaults:
        if eval_expr(cond, env):
            try:
                return _coerce_raw(sym.kind, raw)
            except ValueError as exc:
                raise KconfigError(f"{sym.name}: invalid default {raw!r}: {exc}") from exc
    return zero_default(sym)


def get_range(sym, values=None):
    """Return active (low, high) integer tuple for int/hex symbols, or None."""
    if sym.kind not in ("int", "hex"):
        return None
    env = values or {}
    for lo_raw, hi_raw, cond in sym.ranges:
        if eval_expr(cond, env):
            return (_parse_int_raw(lo_raw), _parse_int_raw(hi_raw))
    return None


def is_visible(sym, values):
    """Return True if all depends-on expressions for sym evaluate to True."""
    return all(eval_expr(expr, values) for expr in sym.depends)


def parse_value(sym, raw, values=None):
    """Parse user input for int/hex/string symbol. Returns (ok, value_or_err)."""
    text = raw.strip()
    if sym.kind == "string":
        return True, text
    if sym.kind == "int":
        try:
            val = int(text, 10)
        except ValueError:
            return False, "Enter a valid base-10 integer."
    elif sym.kind == "hex":
        try:
            val = int(text, 16)
        except ValueError:
            return False, "Enter a valid hexadecimal value (e.g. 0x4000)."
    else:
        return False, f"Unsupported type {sym.kind}."

    rng = get_range(sym, values)
    if rng is not None:
        lo, hi = rng
        if not (lo <= val <= hi):
            if sym.kind == "hex":
                return False, f"Value must be between {hex(lo)} and {hex(hi)}."
            return False, f"Value must be between {lo} and {hi}."
    return True, val


def format_value(sym, val):
    if sym.kind == "bool":
        return "y" if val else "n"
    if sym.kind == "hex":
        return hex(int(val))
    if sym.kind == "int":
        return str(int(val))
    return str(val)


def load_sdkconfig(path):
    """Read sdkconfig -> dict {NAME: raw_str | False} or None if missing."""
    if not os.path.exists(path):
        return None
    cfg = {}
    with open(path) as f:
        for line in f:
            line = line.strip()
            m_unset = _SDKCONFIG_UNSET_RE.match(line)
            if m_unset:
                cfg[m_unset.group(1)] = False
                continue
            m_set = _SDKCONFIG_SET_RE.match(line)
            if m_set:
                cfg[m_set.group(1)] = m_set.group(2).strip()
    return cfg


def _apply_choice_defaults(item, values):
    if isinstance(item, Menu):
        for child in item.items:
            _apply_choice_defaults(child, values)
    elif isinstance(item, Choice):
        visible = [s for s in item.symbols if is_visible(s, values)]
        if not visible:
            return
        selected = next((s for s in visible if values.get(s.name)), None)
        if selected is None:
            for cond, raw in item.defaults:
                if eval_expr(cond, values):
                    cand = next((s for s in visible if s.name == raw), None)
                    if cand is not None:
                        selected = cand
                        break
        if selected is None:
            selected = visible[0]
        for s in item.symbols:
            values[s.name] = (s is selected)


def resolve_values(tree, sdkcfg=None, forced=None):
    """Build typed {sym_name: value} merging Kconfig defaults, sdkconfig, and forced defines."""
    sdkcfg = sdkcfg or {}
    forced = forced or {}
    values = {}

    for sym in tree.order:
        values[sym.name] = zero_default(sym)

    for sym in tree.order:
        if sym.name in forced:
            fval = forced[sym.name]
            if sym.kind == "bool":
                values[sym.name] = True
            elif fval is not None:
                try:
                    values[sym.name] = _coerce_raw(sym.kind, fval)
                except ValueError:
                    values[sym.name] = get_default(sym, values)
            else:
                values[sym.name] = get_default(sym, values)
        elif sym.name in sdkcfg:
            raw = sdkcfg[sym.name]
            if sym.kind == "bool":
                values[sym.name] = bool(raw) and str(raw) not in ("n", "N", "0", "False")
            else:
                try:
                    values[sym.name] = _coerce_raw(sym.kind, str(raw))
                except ValueError:
                    values[sym.name] = get_default(sym, values)
        else:
            values[sym.name] = get_default(sym, values)

    _apply_choice_defaults(tree.root, values)
    return values


def _is_emitted_define(sym, values, forced):
    """Return True if sym should generate a -D flag in sdkconfig.mk."""
    if sym.name in forced:
        return False
    if not is_visible(sym, values):
        return False
    val = values.get(sym.name, zero_default(sym))
    if sym.kind == "bool":
        return bool(val)
    return val != get_default(sym, values)


def _format_c_flag(sym, val):
    name = f"CONFIG_{sym.name}"
    if sym.kind == "bool":
        return f"-D{name}"
    if sym.kind == "string":
        escaped = _escape_str(str(val))
        return f'-D{name}=\\"{escaped}\\"'
    if sym.kind == "hex":
        return f"-D{name}={hex(int(val))}"
    return f"-D{name}={int(val)}"


def _format_macro_name(sym, val):
    name = f"CONFIG_{sym.name}"
    if sym.kind == "bool":
        return name
    if sym.kind == "string":
        return f'{name}="{_escape_str(str(val))}"'
    if sym.kind == "hex":
        return f"{name}={hex(int(val))}"
    return f"{name}={int(val)}"


def active_flags(tree, values, forced=None):
    """List of -D flags to write into sdkconfig.mk."""
    forced = forced or {}
    return [
        _format_c_flag(sym, values.get(sym.name, zero_default(sym)))
        for sym in tree.order
        if _is_emitted_define(sym, values, forced)
    ]


def active_macros(tree, values, forced=None):
    """List of NAME or NAME=VAL strings for IntelliSense (includes forced)."""
    forced = forced or {}
    macros = []
    seen = set()
    for sym in tree.order:
        if not is_visible(sym, values):
            continue
        val = values.get(sym.name, zero_default(sym))
        if _is_emitted_define(sym, values, forced):
            macros.append(_format_macro_name(sym, val))
            seen.add(sym.name)
    for name, val in forced.items():
        if name not in seen:
            macros.append(f"{name}={val}" if val is not None else name)
    return macros


def _write_menu_config(menu, values, lines):
    section_lines = []
    for item in menu.items:
        if isinstance(item, Menu):
            sub_lines = []
            _write_menu_config(item, values, sub_lines)
            if sub_lines:
                section_lines.append("")
                section_lines.append(f"# {item.title}")
                section_lines.extend(sub_lines)
        elif isinstance(item, Choice):
            for sym in item.symbols:
                if not is_visible(sym, values):
                    continue
                if values.get(sym.name):
                    section_lines.append(f"CONFIG_{sym.name}=y")
                else:
                    section_lines.append(f"# CONFIG_{sym.name} is not set")
        elif isinstance(item, Symbol):
            if not is_visible(item, values):
                continue
            val = values.get(item.name, zero_default(item))
            if item.kind == "bool":
                if val:
                    section_lines.append(f"CONFIG_{item.name}=y")
                else:
                    section_lines.append(f"# CONFIG_{item.name} is not set")
            elif item.kind == "string":
                section_lines.append(f'CONFIG_{item.name}="{_escape_str(str(val))}"')
            else:
                section_lines.append(f"CONFIG_{item.name}={format_value(item, val)}")
    lines.extend(section_lines)


def save_sdkconfig(tree, values, forced, sdkconfig_path, sdkconfig_mk_path):
    """Write sdkconfig and sdkconfig.mk from the resolved Kconfig state."""
    cfg_lines = [
        "# File generated by tools/configure.py (Kconfig) - do not edit manually",
        f"# {tree.title}",
    ]
    _write_menu_config(tree.root, values, cfg_lines)
    cfg_lines.append("")

    flags = active_flags(tree, values, forced)
    mk_lines = [
        "# File generated by tools/configure.py (Kconfig) - do not edit manually",
        f"SDKCONFIG_DEFINES = {' '.join(flags)}".rstrip(),
        "",
    ]

    with open(sdkconfig_path, "w") as f:
        f.write("\n".join(cfg_lines))
    with open(sdkconfig_mk_path, "w") as f:
        f.write("\n".join(mk_lines))

    return flags


# -------------------------------------------- Makefile EXTRA_DEFINES (forced)
_EXTRA_DEF_START_RE = re.compile(r"^\s*EXTRA_DEFINES\s*[:+?]?=\s*(.*)$")
_INLINE_DEFINE_RE = re.compile(r"-D([A-Za-z_][A-Za-z0-9_]*)(?:=([^\s#\\]+))?")


def parse_forced_makefile_defines(makefile_path):
    """Return uncommented -D entries in Makefile EXTRA_DEFINES: {NAME: val|None}."""
    if not os.path.exists(makefile_path):
        return {}
    with open(makefile_path) as f:
        lines = f.read().splitlines()

    forced = {}
    in_extra = False
    for line in lines:
        stripped = line.strip()
        if not in_extra:
            m = _EXTRA_DEF_START_RE.match(line)
            if not m:
                continue
            rest = m.group(1)
            continued = rest.rstrip().endswith("\\")
            rest_no_cont = rest.rstrip()[:-1] if continued else rest
            code_part = _strip_comment(rest_no_cont)
            for dm in _INLINE_DEFINE_RE.finditer(code_part):
                forced[dm.group(1)] = dm.group(2)
            in_extra = continued
            continue

        if stripped == "":
            in_extra = False
            continue
        code_part = _strip_comment(line)
        for dm in _INLINE_DEFINE_RE.finditer(code_part):
            forced[dm.group(1)] = dm.group(2)
        if not line.rstrip().endswith("\\"):
            in_extra = False
    return forced
