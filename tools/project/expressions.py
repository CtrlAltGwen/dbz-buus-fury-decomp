"""Script expressions: bytes read by 08004038 <-> readable text.

The evaluator is a stack machine. It is written here like C:

    if (zone == 6 && flag(212)) { return 4; }
    sound_volume(43, 3); reg0 = reg0 + 1;

- `return a, b;` leaves values on the stack then ends (0x11). In a `compute` command, a single value becomes
  the index of the next command.
- `value a;` at the end of a block leaves the value on the stack without ending.
- `if (c) { } else { }` and `repeat (n) { }` are jumps 12/13 and loop 1B/1C.
- Names follow tables 08055098 and 08055478. Jumps take 16 bits, high byte first.
- `bytes 02 0B 11;` keeps code that does not read back identically (none so far).

The assembler follows the original compiler: neighboring constants are grouped by 1D, a lone constant from
0 to 255 uses 00, any other constant uses 01.
"""
import re

# Tables 08055098 (248 commands and reads) and 08055478 (18 writes): name, arguments popped, values returned.
# Meaning of each one: comments in src/gameplay/script_actors.c and src/gameplay/script_game.c.
_READINGS = """
reg0 0 1|reg1 0 1|reg2 0 1|reg3 0 1|ctx0 0 1|ctx1 0 1|ctx2 0 1|ctx3 0 1
part0 0 1|part1 0 1|part2 0 1|part3 0 1|hp 0 1|hp_max 0 1|ep 0 1|ep_max 0 1
zenie 0 1|flash_look 0 1|zone 0 1|room 0 1|variant 0 1|character 0 1|character_name 0 1|character_name_capitals 0 1
answer 0 1|random 1 1|chance 1 1|flag 1 1|not_flag 1 1|set_flag 1 0|clear_flag 1 0|sound 1 0
sound_volume 2 0|stop_sound 1 0|stop_sounds 0 0|music 1 0|stop_music 0 0|show_layer 1 0|hide_layer 1 0|set_layer 2 0
blend_layer 2 0|shift_layer 3 0|transparency 2 0|free_cells 4 0|block_cells 4 0|free_middle 4 0|block_middle 4 0|show_marker 0 0
hide_marker 0 0|view_actor 2 0|view 3 0|follow 1 0|release_view 0 0|extra 3 0|create_object 1 0|count_actors 1 1
open_block 0 0|will_wait 1 0|close_block 0 0|candy_beam 3 0|state_wait 2 0|state 2 0|freeze_shot 3 0|flash 1 0
flash_offset 3 0|shoot_at 3 0|shoot_to 4 0|blink 1 0|go_state_15 4 0|jump 4 0|beam1 3 0|look 2 0
flash_at 3 0|slide 4 0|wait 2 0|actor_sound 2 0|tint_for 5 0|remove 1 0|become_extra 2 0|become_object 2 0
run 4 0|image 3 0|tint 5 0|direction 2 0|angle 2 0|shadow 5 0|display 2 0|shake 3 0
show_object 2 0|animate 7 0|bubble_wait 2 0|bubble 2 0|beam2 3 0|place 3 0|beam3 3 0|walk_actor 4 0
walk 3 0|walk_speed 4 0|scenery_animate 2 0|scenery_hide 1 0|scenery_show 1 0|scenery_flash 3 0|scenery_slide 4 0|scenery_jump 3 0
scenery_wait 2 0|scenery_place 3 0|camera_follow 2 0|camera_go 3 0|camera_stop 1 0|eye_height 1 0|eye_heading 1 0|eye_place 2 0
eye 3 0|keep_map 0 0|map_fade 5 0|map_scene 5 0|map_fade_bare 5 0|resume_map 0 0|enter_fade 5 0|enter 5 0
fade_out 1 0|fade_in 1 0|fade_white 1 0|fade_simple 1 0|mosaic_out 1 0|mosaic_in 1 0|lightning 1 0|items 1 1
receive_item 1 0|add_items 2 0|take_item 1 0|take_items 2 0|drop 1 0|throw_item 1 0|throw_equipment 1 0|drop_at 3 0
wait_frames 1 0|wait_key 0 0|create_zone 1 0|rebuild_zones 0 0|save 1 1|choose_character 0 0|quit 0 0|bar 1 0
bar_bounds 3 0|remove_bar 0 0|equipment 1 1|give_equipment 1 0|take_equipment 1 0|change_character 1 0|present 1 1|add_character 1 0
remove_character 1 0|allow_character 1 0|forbid_character 1 0|transformed 0 1|character_record 1 1|change_form 2 0|small_image 2 0|large_image 2 0
spot 4 0|actor_x 1 1|actor_y 1 1|actor_direction 1 1|learn 2 0|forget 2 0|replace_attack 3 0|fusion_game 1 1
fuse 5 0|create_character_at 3 0|create_character 1 0|compass 0 0|compass_goal 2 0|rebuild_map 0 0|countdown 1 0|stop_countdown 0 0
show_countdown 0 0|hide_time 0 0|notice 3 0|sine 2 1|cosine 2 1|run_script 1 0|run_script1 2 0|run_script2 3 0
run_script3 4 0|run_script4 5 0|flag_number 2 1|set_flag_number 3 0|show_time 0 0|hide_time2 0 0|reset_time 0 0|start_time 0 0
stop_time 0 0|time 0 1|experience 1 0|character_experience 0 1|wait_free 0 0|forget_free 0 0|press_game 0 0|blow_game 1 1
character_level 0 1|remove_labels 0 0|heal_all 0 0|free_x 3 1|free_y 3 1|shop_line 4 0|purchase 0 0|sale 1 0
form 1 0|credits 0 0|press_a 0 1|member_name 1 1|sleep 0 0|worn_equipment 1 1|evaluate 1 0|evaluate1 2 0
evaluate2 3 0|choose_place 1 0|place_name 2 0|map_setting 1 0|scenery_depth 2 0|total_experience 0 1|text 1 1|regeneration_bonus 1 0
reflect_bonus 1 0|bonus_end 1 0|bonus_pow 1 0|bonus_spd 1 0|bonus_str 1 0|half_guard_share 0 0|half_attack_cost 0 0|half_guard_cost 0 0
slow_fatigue 0 0|set_attack 3 0|attack_level 2 1|reveal_map 0 0|world_marker 3 0|points 1 1|add_points 2 0|remove_notice 0 0
height 2 0|remove_equipment 2 0|bonus 5 0|raise_level 2 0|disc 4 0|critical_bonus 1 0|copy_detected 0 1|shield 1 0
"""
READINGS = [(n, int(a), int(s)) for n, a, s in
            (x.split() for x in _READINGS.strip().replace("\n", "|").split("|"))]
assert len(READINGS) == 248
NUMBER = {n: i for i, (n, _, _) in enumerate(READINGS)}
assert len(NUMBER) == 248
WRITES = 18                                  # the first 18 variables can be written
OPERATORS = {0x04: ("&&", 2), 0x05: ("||", 1), 0x07: ("+", 5), 0x08: ("-", 5), 0x09: ("*", 6),
              0x0A: ("/", 6), 0x0B: ("==", 3), 0x0C: ("!=", 3), 0x0D: (">", 4), 0x0E: (">=", 4),
              0x0F: ("<", 4), 0x10: ("<=", 4), 0x1E: ("%", 6)}
CODES = {s: (o, p) for o, (s, p) in OPERATORS.items()}


class Error(ValueError):
    pass


def _count(data, p):
    x = 0
    while True:
        c = data[p]
        p += 1
        x = (x << 7) | (c & 0x7F)
        if not c & 0x80:
            return (-(x >> 1) if x & 1 else x >> 1), p


def _encode_number(n):
    x = -n * 2 + 1 if n < 0 else n * 2
    if not 0 <= x < 1 << 32:
        raise Error(f"number out of range: {n}")
    out = [x & 0x7F]
    while x := x >> 7:
        out.append(0x80 | x & 0x7F)
    return bytes(reversed(out))


def cut(data, p):
    """Instructions [(position, code, argument)] and position after the final 11."""
    out, far = [], p
    while True:
        start, o = p, data[p]
        p += 1
        arg = None
        if o in (0, 2, 3, 0x12, 0x13) or 0x15 <= o <= 0x1A or o == 0x1C:
            arg = data[p]
            p += 1
            if o in (0x12, 0x13, 0x1C):
                arg = arg << 8 | data[p]         # counted from the offset itself
                p += 1
            if o in (0x12, 0x13):
                far = max(far, start + 1 + arg)
            if o == 2 and arg >= len(READINGS) or (o == 3 or 0x15 <= o <= 0x1A) and arg >= WRITES:
                raise Error(f"variable {arg} unknown")
        elif o == 1:
            arg, p = _count(data, p)
        elif o == 0x1D:
            n, arg = data[p], []
            p += 1
            for _ in range(n or 1):
                x, p = _count(data, p)
                arg.append(x)
        elif o > 0x1E:
            raise Error(f"code {o:02X} unknown")
        out.append((start, o, arg))
        if o == 0x11 and start >= far:
            return out, p


# --- Disassembly ---

def _block(ins, start, finish, positions, indent, output=None):
    """Translate the instructions in [start, end[ into lines. The stack must be empty at both ends.
    output: where the jump after `end` leads. The compiler sends jumps that would target `end` straight there."""
    stack, lines, i = [], [], start
    margin = "    " * indent

    def popped():
        if not stack:
            raise Error("empty stack")
        return stack.pop()

    def instruction(text):
        if stack:
            raise Error("statement inside an expression")
        lines.append(margin + text)

    while i < finish:
        _, o, arg = ins[i]
        i += 1
        if o in (0, 1):
            stack.append((str(arg), 9))
        elif o == 0x1D:
            stack.extend((str(x), 9) for x in arg)
        elif o == 2:
            name, n, returned = READINGS[arg]
            args = [popped()[0] for _ in range(n)][::-1]
            text = name if returned and not n else f"{name}({', '.join(args)})"
            if returned:
                stack.append((text, 9))
            else:
                instruction(text + ";")
        elif o == 3:
            value = popped()[0]
            instruction(f"{READINGS[arg][0]} = {value};")
        elif o in OPERATORS:
            signed, rank = OPERATORS[o]
            (b, rb), (a, ra) = popped(), popped()
            a = f"({a})" if ra < rank else a
            b = f"({b})" if rb <= rank else b
            stack.append((f"{a} {signed} {b}", rank))
        elif o == 6:
            a, ra = popped()
            stack.append((f"-({a})" if ra < 9 or a[0] == "-" or a.isdigit() else f"-{a}", 8))
        elif o == 0x11:
            if i == len(ins) and not stack and indent == 0:
                break  # natural end
            text = "return" + (" " + ", ".join(t for t, _ in stack) if stack else "") + ";"
            stack.clear()
            instruction(text)
        elif o == 0x13:
            condition = popped()[0]
            bound = lambda place: finish if place is not None and place == output else place
            target = bound(positions.get(ins[i - 1][0] + 1 + arg))
            if target is None or target > finish:
                raise Error("jump out of the block")
            other, last = None, ins[target - 1]
            if target > i and last[1] == 0x12:
                far = positions.get(last[0] + 1 + last[2])
                other = bound(far)
                if other is None or other > finish or other < target:
                    raise Error("jump out of the block")
            instruction(f"if ({condition}) {{")
            if other is None:
                lines += _block(ins, i, target, positions, indent + 1, output if target == finish else None)
            else:
                lines += _block(ins, i, target - 1, positions, indent + 1, far)
                lines.append(margin + "} else {")
                lines += _block(ins, target, other, positions, indent + 1, output if other == finish else None)
            lines.append(margin + "}")
            i = target if other is None else other
        elif o == 0x1B:
            rounds = popped()[0]
            level, j = 1, i
            while level:
                level += {0x1B: 1, 0x1C: -1}.get(ins[j][1], 0)
                j += 1
            if ins[j - 1][0] + 1 - ins[j - 1][2] != ins[i][0]:
                raise Error("irregular loop")
            instruction(f"repeat ({rounds}) {{")
            lines += _block(ins, i, j - 1, positions, indent + 1)
            lines.append(margin + "}")
            i = j
        elif o in (0x15, 0x18):
            instruction(f"{READINGS[arg][0]}{'++' if o == 0x15 else '--'};")
        elif o in (0x16, 0x19):
            stack.append((f"{'++' if o == 0x16 else '--'}{READINGS[arg][0]}", 9))
        elif o in (0x17, 0x1A):
            stack.append((f"{READINGS[arg][0]}{'++' if o == 0x17 else '--'}", 9))
        else:
            raise Error(f"code {o:02X} not translated")
    if stack:
        if not indent:
            raise Error("forgotten value")
        text = "value " + ", ".join(t for t, _ in stack) + ";"
        stack.clear()
        instruction(text)
    return lines


def disassemble(data, p=0):
    """Source lines and position after the expression."""
    ins, finish = cut(data, p)
    try:
        lines = _block(ins, 0, len(ins), {q: i for i, (q, _, _) in enumerate(ins)}, 0)
        if assembler("\n".join(lines)) == data[p:finish]:
            return lines, finish
    except (Error, IndexError):
        pass
    return [f"bytes {data[p:finish].hex(' ')};"], finish


# --- Assembly ---

_TOKEN = re.compile(r"\s*(?:#[^\n]*\n?\s*)*(?:(\d+)|(\w+)|(\+\+|--|&&|\|\||[=!<>]=|[-+*/%<>=(){},;]))")


class _Reader:
    def __init__(self, text):
        self.text, self.tokens, p = text, [], 0
        text = text.rstrip()
        while p < len(text):
            m = _TOKEN.match(text, p)
            if not m:
                if not re.sub(r"#[^\n]*", "", text[p:]).strip():
                    break
                raise Error(f"not understood: {text[p:p + 30]!r}")
            self.tokens.append(m[1] or m[2] or m[3])
            p = m.end()
        self.i = 0

    def view(self, n=0):
        return self.tokens[self.i + n] if self.i + n < len(self.tokens) else None

    def take(self, expected=None):
        j = self.view()
        if j is None or expected is not None and j != expected:
            raise Error(f"'{expected or 'sequence'}' expected, '{j}' found")
        self.i += 1
        return j


# Intermediate code: ("n", value), raw bytes, or nested lists resolved when written.

def _emit(code):
    """Bytes of a sequence of elements. Neighboring constants are grouped."""
    out, wait = bytearray(), []

    def drain():
        if len(wait) == 1:
            out.extend((0, wait[0]) if 0 <= wait[0] < 256 else b"\x01" + _encode_number(wait[0]))
        elif wait:
            for i in range(0, len(wait), 255):
                lot = wait[i:i + 255]
                out.extend((0x1D, len(lot)))
                for n in lot:
                    out.extend(_encode_number(n))
        wait.clear()

    for e in code:
        if isinstance(e, int):
            wait.append(e)
        else:
            drain()
            out += e
    drain()
    return bytes(out)


def _variable(name, write=False):
    if name not in NUMBER:
        raise Error(f"unknown name: {name}")
    n = NUMBER[name]
    if write and n >= WRITES:
        raise Error(f"{name} cannot be written")
    return n


def _call(lx, name, code):
    n = _variable(name)
    _, expected, returned = READINGS[n]
    given = 0
    if lx.view() == "(":
        lx.take()
        while lx.view() != ")":
            if given:
                lx.take(",")
            _compute(lx, 0, code)
            given += 1
        lx.take(")")
    if given != expected:
        raise Error(f"{name} : {expected} arguments expected, {given} given")
    code.append(bytes((2, n)))
    return returned


def _factor(lx, code):
    j = lx.take()
    if j == "(":
        _compute(lx, 0, code)
        lx.take(")")
    elif j == "-" and lx.view().isdigit():
        code.append(-int(lx.take()))
    elif j == "-":
        _factor(lx, code)
        code.append(b"\x06")
    elif j in ("++", "--"):
        code.append(bytes((0x16 if j == "++" else 0x19, _variable(lx.take(), True))))
    elif j.isdigit():
        code.append(int(j))
    elif lx.view() in ("++", "--"):
        code.append(bytes((0x17 if lx.take() == "++" else 0x1A, _variable(j, True))))
    elif not _call(lx, j, code):
        raise Error(f"{j} does not return a value")


def _compute(lx, rank, code):
    _factor(lx, code)
    while lx.view() in CODES and CODES[lx.view()][1] > rank:
        o, r = CODES[lx.take()]
        _compute(lx, r, code)
        code.append(bytes((o,)))


def _block_source(lx):
    lx.take("{")
    code = bytearray()
    while lx.view() != "}":
        code += _instruction(lx)
    lx.take("}")
    return bytes(code)


def _jump(code, n):
    if n > 65535:
        raise Error(f"block of {n} bytes, 65535 at most")
    return bytes((code, n >> 8, n & 255))


def _instruction(lx):
    j, code = lx.take(), []
    if j == "if":
        lx.take("(")
        _compute(lx, 0, code)
        lx.take(")")
        body = _block_source(lx)
        if lx.view() == "else":
            lx.take()
            other = _block_source(lx)
            body += _jump(0x12, len(other) + 2)
            return _emit(code) + _jump(0x13, len(body) + 2) + body + other
        return _emit(code) + _jump(0x13, len(body) + 2) + body
    if j == "repeat":
        lx.take("(")
        _compute(lx, 0, code)
        lx.take(")")
        body = _block_source(lx)
        return _emit(code) + b"\x1B" + body + _jump(0x1C, len(body) + 1)
    if j in ("return", "value"):
        while lx.view() != ";":
            if code:
                lx.take(",")
            _compute(lx, 0, code)
        if j == "return":
            code.append(b"\x11")
    elif lx.view() == "=":
        lx.take()
        _compute(lx, 0, code)
        code.append(bytes((3, _variable(j, True))))
    elif lx.view() in ("++", "--"):
        code.append(bytes((0x15 if lx.take() == "++" else 0x18, _variable(j, True))))
    elif _call(lx, j, code):
        raise Error(f"value of {j} unused")
    lx.take(";")
    return _emit(code)


def _chain(code):
    """A jump that leads to another jump goes straight to its target, as in the original code."""
    ins, _ = cut(code, 0)
    jumps = {p: p + 1 + arg for p, o, arg in ins if o == 0x12}
    for p, o, arg in ins:
        if o in (0x12, 0x13):
            goal = p + 1 + arg
            while goal in jumps:
                goal = jumps[goal]
            code[p:p + 3] = _jump(o, goal - p - 1)
    return bytes(code)


def assembler(text):
    """Bytes of an expression, final 11 included."""
    if text.strip().startswith("bytes "):
        return bytes.fromhex(text.strip()[7:].rstrip("; \n"))
    lx, code, finished = _Reader(text), bytearray(), False
    while lx.view() is not None:
        finished = lx.view() == "return"
        code += _instruction(lx)
    return _chain(code + (b"" if finished else b"\x11"))
