"""Make the portable copy of the game modules from the byte-matching decomp.

usage: python tools/mkport.py decomp/src src/game

The decomp stays exactly as it is (it compiles to the original bytes with
Turbo C++ 3.0). This script copies the game modules and applies only what a
modern 32/64-bit compiler needs:

  - int / unsigned int / long become i16 / u16 / i32 / u32, so arithmetic and
    memory layout stay 16-bit like the original (room files are read straight
    into int arrays, for example)
  - DOS headers become compat.h
  - string literals the game writes into get a writable static copy (WSTR)
  - the few inline asm blocks become C, and a handful of other spots marked
    PORT: below
"""
import sys, re, os

src, out = sys.argv[1], sys.argv[2]
MODULES = ['CARNAGE.H', 'DWS.H', 'XTERM1.CPP', 'COLLIDE.CPP', 'MONSTER.CPP', 'OPTIONS.CPP', 'SOUND.CPP']

def types(s):
    s = re.sub(r'\bunsigned long\b', 'u32', s)
    s = re.sub(r'\blong\b', 'i32', s)
    s = re.sub(r'\bunsigned int\b', 'u16', s)
    s = re.sub(r'\bint\b', 'i16', s)
    return s


def fullstrings(s):
    # C allows "abc" to fill char x[3] exactly (no terminating NUL); C++ doesn't.
    # Spell those strings out as character lists.
    def fix_decl(m):
        width = int(m.group(2))
        def fix_str(sm):
            body = sm.group(0)[1:-1]
            chars = re.findall(r'\\.|.', body)
            if len(chars) != width: return sm.group(0)
            return '{' + ', '.join("'" + (c if c != "'" else "\\'") + "'" for c in chars) + '}'
        return m.group(1) + re.sub(r'"(?:[^"\\]|\\.)*"', fix_str, m.group(3))
    return re.sub(r'(char \w+\[\d+\]\[(\d+)\] = )(\{.*\};)', fix_decl, s)

def patch(s, old, new, name, count=1):
    n = s.count(old)
    if n != count:
        sys.exit(f"{name}: expected {count} of {old!r}, found {n}")
    return s.replace(old, new)

PLAYER_X = 'sd[0][9] + (sd[0][2] >> 1)'

def sound_positions(s, name):
    out, func, params, n = [], '', '', 0
    for line in s.split('\n'):
        m = re.match(r'^[a-z][\w ]*?(\w+)\((.*)\)$', line)
        if m: func, params = m.group(1), m.group(2)
        m = re.search(r'soundplay\(([34]), ', line)
        if m:
            if 'sound_ouhoffset' in line or 'sound_yehaoffset' in line or func.startswith('player'):
                x = PLAYER_X
            elif 'char num' in params or 'int num' in params:
                x = 'sd[num][9] + (sd[num][2] >> 1)'
            elif 'int x' in params:
                x = 'x'
            elif func == 'pshotcollision' and 'knister' in line:
                x = 'sd[count][9] + (sd[count][2] >> 1)'
            else:
                x = None   # from the last effects event, or the middle
            if x:
                line = line.replace('soundplay(', 'soundplay_at(%s, ' % x, 1) + '  // PORT: stereo'
                n += 1
        out.append(line)
    print(f'{name}: {n} sounds placed')
    return '\n'.join(out)

def wstr(s):
    # x = "literal";  ->  x = WSTR("literal");   (also for declarations)
    return re.sub(r'(\b\w+ = )("(?:[^"\\]|\\.)*")(;)', r'\1WSTR(\2)\3', s)

for name in MODULES:
    s = open(os.path.join(src, name), encoding='latin-1').read()
    s = s.replace('\r\n', '\n')
    s = re.sub(r'#include <(stdlib|iostream|dos)\.h>\n', '', s)
    if name.endswith('.CPP'):
        s = s.replace('#include "CARNAGE.H"', '#include "compat.h"\n#include "CARNAGE.H"', 1)
        s = wstr(s)
        s = fullstrings(s)
        s = re.sub(r'\bregister ', '', s)
    if name == 'CARNAGE.H':
        s = '#include "compat.h"\n' + s
        s = patch(s, 'extern char keybstatus[256];',
                  '// PORT: volatile -- the keyboard "interrupt" runs on another thread\nextern volatile char keybstatus[256];', name)
        s = patch(s, 'extern void interrupt (far *oldkeybhandler)(...);\n', '', name)
        s = patch(s, 'void interrupt newkeybhandler(...);\n', 'void newkeybhandler(unsigned char scancode);\n', name)
    if name == 'DWS.H':
        s = patch(s, 'unsigned char far *snd;', 'char far *snd;  // PORT: the game assigns char pointers', name)
        s = s.replace(' far pascal ', ' ')  # PORT: plain C calls (windows.h defines pascal)
    if name == 'XTERM1.CPP':
        s = patch(s, 'int main(int argc, char *argv[])', 'int carnage_main(int argc, char *argv[])  // PORT: called from the shell', name)
        s = patch(s, '''	asm push ds
	asm push si
	asm mov ax,screen2seg
	asm mov ds,ax
	asm mov ax,0xf000
	asm mov si,ax
	asm mov cx,0x500
clearhud:
	asm xor ax,ax
	asm mov [si],ax
	asm add si,2
	asm loop clearhud
	asm pop si
	asm pop ds
''', '''	// PORT: was inline asm clearing the status-bar rows of the background page
	memset(MK_FP(screen2seg, 0xF000), 0, 0x500 * 2);
''', name)
        s = patch(s, '''			asm mov al,0
			asm mov dx,0x3c8
			asm out dx,al
			asm inc dx
			asm mov al,blitz_red
			asm out dx,al
			asm mov al,blitz_green
			asm out dx,al
			asm mov al,blitz_blue
			asm out dx,al
''', '''			// PORT: was inline asm setting colour 0 (the lightning flash)
			outportb(0x3C8, 0);
			outportb(0x3C9, blitz_red);
			outportb(0x3C9, blitz_green);
			outportb(0x3C9, blitz_blue);
''', name)
    if name == 'OPTIONS.CPP':
        s = patch(s, '''	asm mov ah, 0x48
	asm mov bx, 0xFFFF
	asm int 0x21
	asm mov memory, bx
''', '''	memory = 40000;  // PORT: was a DOS memory query; report plenty of free paragraphs
''', name)
        for seg in ('screen2seg', 'screen1seg'):
            s = patch(s, '\tasm push ds\n\tasm push si\n\n\tasm mov ah, 0x3F\n\tasm mov bx, handle\n\tasm mov cx, 0xFA00\n\tasm mov ds, screen2seg\n\tasm mov dx, 0\n\tasm mov si, dx\n\n\tasm int 0x21\n\n\tasm pop si\n\tasm pop ds\n\n'.replace('screen2seg', seg),
                      '\t// PORT: was a DOS read (INT 21h) of 64000 bytes straight into the page\n\treadfile((char *)MK_FP(%s, 0), 0xFA00, handle);\n\n' % seg, name)
        # tell the shell when letters are wanted, so Android can show its keyboard
        s = patch(s, '\tloadfile("graphics\\\\line.res", linegraphic, 448);\n',
                  '\tloadfile("graphics\\\\line.res", linegraphic, 448);\n\tsys_text_input(1);  // PORT: the shell can show a keyboard\n', name)
    if name == 'COLLIDE.CPP':
        # wall marks: where a player shot hits a wall, a point on the wall
        s = patch(s, '\t\t\t\tif (pshot[count][1] != 6)\n\t\t\t\t{\n\t\t\t\t\tpshot[count][8] = 1;\n',
                  '\t\t\t\tif (pshot[count][1] != 6)\n\t\t\t\t{\n'
                  '\t\t\t\t\tif (pshot[count][8] == 0)  // PORT: effects, wall marks\n'
                  '\t\t\t\t\t\tsys_event(SYS_EV_WALLHIT, sys_clamp((a1 + a2) >> 1, x1 + 1, x2 - 1), sys_clamp((b1 + b2) >> 1, y1 + 1, y2 - 1), pshot[count][1]);\n'
                  '\t\t\t\t\tpshot[count][8] = 1;\n', name)
    if name == 'OPTIONS.CPP':
        # Level select: Up and Down fill in each level's password
        s = patch(s, '\t\tsetsprite(linegraphic, 49, 114, 200, 0);\n\n\t\tflipscreen();\n',
                  '\t\tsetsprite(linegraphic, 49, 114, 200, 0);\n\t\tif (whatfor == 0) sys_level_select(letterstring, &xpos);  // PORT: Level select\n\n\t\tflipscreen();\n', name)
        s = patch(s, '\t} while (letter != 13 && letter != 27);\n\tkeybstatus[28] = keybstatus[1] = 0;\n',
                  '\t} while (letter != 13 && letter != 27);\n\tsys_text_input(0);  // PORT\n\tkeybstatus[28] = keybstatus[1] = 0;\n', name)
    # Controls: twin-stick (and mouse) aim, in 8 or 16 directions
    if name == 'MONSTER.CPP':
        # a scatter bomb's bombs going off on their own: an event too (512), for the debris
        s = patch(s, '\t\tif (pshot[num][20]++ == pshot[num][21])\n\t\t{\n',
                  '\t\tif (pshot[num][20]++ == pshot[num][21])\n\t\t{\n\t\t\tsys_event(SYS_EV_EXPLODE, pshot[num][9] + 3, pshot[num][10] + 3, 32 | 512);  // PORT: effects\n', name)
        s = patch(s, '\t\tif (buttonfire == 1 && playerrunningcounter == 0) ctrl = 1;\n',
                  '\t\tif (buttonfire == 1 && playerrunningcounter == 0) ctrl = 1;\n'
                  '\t\tif (sys_aim_dir() >= 0 && playerrunningcounter == 0 && demomode == 0)  // PORT: aim with the right stick or the mouse\n'
                  '\t\t{\n'
                  '\t\t\tshootrotation = ((sys_aim_dir() + 1) >> 1) & 7;\n'
                  '\t\t\tif (sys_aim_fires()) { buttonfire = 1; ctrl = 1; }\n'
                  '\t\t}\n', name)
        s = patch(s, '\t\tcount2 = shootrotation * 2 + count - 1;\n\t\tif (count2 < 0) count2 = 15;\n',
                  '\t\tcount2 = sys_shot_dir(shootrotation) + count - 1;  // PORT: was shootrotation * 2 (16-direction aim)\n\t\tif (count2 < 0) count2 = 15;\n\t\tif (count2 > 15) count2 = 0;  // PORT\n', name)
    # enemies coming out of a spawn tunnel (Sparkles)
    if name == 'MONSTER.CPP':
        s = patch(s, 'void maketbg(int num, int x, int y, int g)\n{\n\tchar count;\n\n',
                  'void maketbg(int num, int x, int y, int g)\n{\n\tchar count;\n\n\tsys_event(SYS_EV_SPAWN, x + (generated[num - 1][2] >> 1), y + (generated[num - 1][3] >> 1), 0);  // PORT: effects\n', name)
    # the mega bomb pickup (it clears the room with a white flash)
    if name == 'MONSTER.CPP':
        s = patch(s, '\tif (sd[num][18] == 23)\n\t\tif (effect == 0)\n\t\t{\n\t\t\teffect = 2;\n\t\t\tfxcounter = 0;\n',
                  '\tif (sd[num][18] == 23)\n\t\tif (effect == 0)\n\t\t{\n\t\t\teffect = 2;\n\t\t\tfxcounter = 0;\n\t\t\tsys_event(SYS_EV_NUKE, sd[0][9] + (sd[0][2] >> 1), sd[0][10] + (sd[0][3] >> 1), 0);  // PORT: effects\n', name)
    # the pause screen: the shell lets A, B and Start resume (sys_game_paused)
    if name == 'XTERM1.CPP':
        s = patch(s, '\t\t\t\t\tdo ; while (keybstatus[25] == 0 && keybstatus[1] == 0);\n',
                  '\t\t\t\t\tsys_game_paused(1);  // PORT\n\t\t\t\t\tdo ; while (keybstatus[25] == 0 && keybstatus[1] == 0);\n\t\t\t\t\tsys_game_paused(0);  // PORT\n', name)
    # the abort question (Esc in a room): the shell answers it from the pad
    if name == 'XTERM1.CPP':
        s = patch(s, '\t\t\t\t\texitmain = 3;\n\t\t\t\t\tdo\n',
                  '\t\t\t\t\texitmain = 3;\n\t\t\t\t\tsys_game_paused(2);  // PORT\n\t\t\t\t\tdo\n', name)
        s = patch(s, '\t\t\t\t\t} while (exitmain == 3);\n',
                  '\t\t\t\t\t} while (exitmain == 3);\n\t\t\t\t\tsys_game_paused(0);  // PORT\n', name)
    # Layers: scorch and blood belong to one room
    if name == 'XTERM1.CPP':
        s = patch(s, 'int roomsetup(int room, int fadeoutflag, int newy, int doorx, int doory, int doorr)\n{\n',
                  'int roomsetup(int room, int fadeoutflag, int newy, int doorx, int doory, int doorr)\n{\n\tsys_event(SYS_EV_ROOM, 0, 0, room);  // PORT: layers\n', name)
    # Widescreen: the shell needs to know when the rooms are showing
    if name == 'XTERM1.CPP':
        s = patch(s, 'void statusline(void)\n{\n\tstatic char healthbarcount = 0, lifeanimcount = 0, bombanimcount = 0, counter = 0, flag = 0;\n',
                  'void statusline(void)\n{\n\tstatic char healthbarcount = 0, lifeanimcount = 0, bombanimcount = 0, counter = 0, flag = 0;\n\tsys_playfield(1);  // PORT: Widescreen\n', name)
    if name == 'OPTIONS.CPP':
        s = patch(s, 'void loadscreen(char far *buffer)\n{\n\tunsigned int handle;\n',
                  'void loadscreen(char far *buffer)\n{\n\tunsigned int handle;\n\tsys_playfield(0);  // PORT: Widescreen\n', name)
    # effects and rumble: tell the shell what's happening (sys_event)
    if name == 'COLLIDE.CPP':
        for fn, half, size, ev in (('initexplo16', 10, 16, 'SYS_EV_EXPLODE'), ('initexplo32', 20, 32, 'SYS_EV_EXPLODE'),
                                   ('initexplo10', 5, 10, 'SYS_EV_EXPLODE'), ('initbloodexplo', 16, 32, 'SYS_EV_BLOOD')):
            s = patch(s, 'void %s(int x, int y)\n{\n' % fn,
                      'void %s(int x, int y)\n{\n\tsys_event(%s, x + %d, y + %d, %d);  // PORT: effects\n' % (fn, ev, half, half, size), name)
        s = patch(s, '\t\t\t\t\t\thealth -= sd[count][43];\n',
                  '\t\t\t\t\t\thealth -= sd[count][43];\n\t\t\t\t\t\tsys_event(SYS_EV_HURT, sd[0][9] + (sd[0][2] >> 1), sd[0][10] + (sd[0][3] >> 1), sd[count][43]);  // PORT: effects\n', name)
        s = patch(s, '\t\t\t\tif (hitflag == 1)\n\t\t\t\t{\n',
                  '\t\t\t\tif (hitflag == 1)\n\t\t\t\t{\n\t\t\t\t\tsys_event(SYS_EV_HIT, pshot[count2][9] + ((pshot[count2][4] + pshot[count2][6]) >> 1),\n\t\t\t\t\t\tpshot[count2][10] + ((pshot[count2][5] + pshot[count2][7]) >> 1), sd[count][45]);  // PORT: effects (value: how it blows up, 25 = blood)\n\t\t\t\t\t// enemies that take damage; not explosions, shots, the spawn tunnels, or the wall turrets (their sprites carry a piece of the wall)\n\t\t\t\t\tif (sd[count][49] == 1 && sd[count][1] > 5 && sd[count][1] != 10 && sd[count][1] != 20 && sd[count][1] != 22)\n\t\t\t\t\t\tsys_hit_flash(count);  // PORT: effects, hit flash\n', name)
        s = patch(s, 'void blowup(char count, char type)\n{\n\tint extra;\n\tchar count2, extra2;\n\n',
                  'void blowup(char count, char type)\n{\n\tint extra;\n\tchar count2, extra2;\n\n\tsys_event(SYS_EV_KILL, sd[count][9] + (sd[count][2] >> 1), sd[count][10] + (sd[count][3] >> 1),\n\t\tsd[count][45] | (sd[count][2] << 8) | ((long)sd[count][44] << 16));  // PORT: effects (how it blows up, its width, its points)\n', name)
    if name == 'MONSTER.CPP':
        s = patch(s, 'void initplayershot(int x, int y)\n{\n\tchar count, count2;\n\tint dx, dy;\n',
                  'void initplayershot(int x, int y)\n{\n\tchar count, count2;\n\tint dx, dy;\n\tsys_event(SYS_EV_FIRE, x + playershotoffset[supermario][shootrotation][0],\n\t\ty + playershotoffset[supermario][shootrotation][1], shootrotation);  // PORT: effects, at the gun\n', name)
        s = patch(s, '\t\t\t\t\tbombs--;\n', '\t\t\t\t\tbombs--;\n\t\t\t\t\tsys_event(SYS_EV_BOMB, sd[0][9] + 5, sd[0][10] + 5, 0);  // PORT: effects\n', name)
        s = patch(s, 'void playerdeath(void)\n{\n',
                  'void playerdeath(void)\n{\n\tsys_event(SYS_EV_DEATH, sd[0][9] + (sd[0][2] >> 1), sd[0][10] + (sd[0][3] >> 1), 0);  // PORT: effects\n', name)
    # Skip waits (a setting): any key, button or tap ends the logo and screen waits
    if name == 'OPTIONS.CPP':
        s = patch(s, 'if (keybstatus[57] | keybstatus[1] == 1) goto skipintro;',
                  'if (keybstatus[57] | keybstatus[1] == 1 || sys_skip_active()) goto skipintro;  // PORT: Skip waits', name, count=4)
        # Cheats: a game played with one on doesn't go in the high scores
        s = patch(s, '\t\t\tif (flagxx == 0) checkhighscore();\n',
                  '\t\t\tif (!sys_cheated() && flagxx == 0) checkhighscore();  // PORT: cheats\n', name)
        s = patch(s, '\tfor (count = 0; count < waitperiod; count++)\n\t{\n\t\tchecktimer();\n',
                  '\tfor (count = 0; count < waitperiod; count++)\n\t{\n\t\tif (count > 0 && sys_skip_active()) break;  // PORT: Skip waits\n\t\tchecktimer();\n', name)
        s = patch(s, '\tfor (count = 80; count >= 0; count -= 16)\n\t{\n\t\tchecktimer();\n\t\tincscale(spritebuffer + 20000,',
                  '\tfor (count = 80; count >= 0; count -= 16)\n\t{\n\t\tif (count < 80 && sys_skip_active()) goto skipintro;  // PORT: Skip waits\n\t\tchecktimer();\n\t\tincscale(spritebuffer + 20000,', name)
    if name == 'SOUND.CPP':
        # More voices: a new sound on channel 3 or 4 lets the last one ring out
        # instead of cutting it off (sys_sound_replaced decides)
        for ch in ('dplay3', 'dplay4'):
            s = patch(s, '\t\t\tif (status != 0)\n\t\t\t\tdws_DDiscard(%s.soundnum);\n' % ch,
                      '\t\t\tif (status != 0)\n\t\t\t\tsys_sound_replaced(%s.soundnum);  // PORT: More voices\n' % ch, name)
        for ch in ('dplay1a', 'dplay2', 'dplay3', 'dplay4'):
            s = patch(s, '\t\tdo ; while (!dws_DSoundStatus(%s.soundnum, &status) ||\n' % ch,
                      '\t\tdo { if (sys_skip_active()) break; } while (!dws_DSoundStatus(%s.soundnum, &status) ||  // PORT: Skip waits\n' % ch, name)
    if name == 'SOUND.CPP':
        # Borland evaluated arguments right to left, so the ++ in the high-word
        # argument happened before the low word was read. Spell that out.
        old = '''		transferfromXMS(16000, music1XMShandle, sound_musicoffset[musicsequence[num - 1][current_musicsequence] - 1][0],
			*(sound_musicoffset[musicsequence[num - 1][current_musicsequence++] - 1] + 1), @BUF@);'''
        for buf in ('musicbuffer', 'musicbuffer + 16000'):
            o = old.replace('@BUF@', buf)
            s = patch(s, o, '''		{	// PORT: Borland evaluated these arguments right to left; keep that order
			unsigned int hi = *(sound_musicoffset[musicsequence[num - 1][current_musicsequence++] - 1] + 1);
			unsigned int lo = sound_musicoffset[musicsequence[num - 1][current_musicsequence] - 1][0];
			transferfromXMS(16000, music1XMShandle, lo, hi, @BUF@);
		}'''.replace('@BUF@', buf), name)
    # Stereo: tell the mixer where a sound comes from. Each soundplay on
    # channel 3 or 4 becomes soundplay_at(x, ...) with the sprite's (num), the
    # shot's (x) or the player's centre, from the function it's in.
    if name in ('COLLIDE.CPP', 'MONSTER.CPP'):
        s = sound_positions(s, name)
    if name == 'COLLIDE.CPP':
        # player bomb shots blowing up had no event (for the effects and the pan)
        for c in ('count2', 'count'):
            s = patch(s, '\t\t\t\t\t\tif (playershotgraphic2[%s] == spritebuffer + bomboffset)\n\t\t\t\t\t\t{\n\t\t\t\t\t\t\tsoundplay(3, 0, sound_explo2offset, 500, 1);\n' % c
                      if c == 'count2' else
                      '\t\t\t\telse if (playershotgraphic2[%s] == spritebuffer + bomboffset)\n\t\t\t\t{\n\t\t\t\t\tsoundplay(3, 0, sound_explo2offset, 500, 1);\n' % c,
                      ('\t\t\t\t\t\tif (playershotgraphic2[%s] == spritebuffer + bomboffset)\n\t\t\t\t\t\t{\n\t\t\t\t\t\t\tsys_event(SYS_EV_EXPLODE, pshot[%s][9] + 3, pshot[%s][10] + 3, 32 | 256);  // PORT: effects (256: from the scatter bomb)\n\t\t\t\t\t\t\tsoundplay(3, 0, sound_explo2offset, 500, 1);\n' % (c, c, c))
                      if c == 'count2' else
                      ('\t\t\t\telse if (playershotgraphic2[%s] == spritebuffer + bomboffset)\n\t\t\t\t{\n\t\t\t\t\tsys_event(SYS_EV_EXPLODE, pshot[%s][9] + 3, pshot[%s][10] + 3, 32 | 256);  // PORT: effects (256: from the scatter bomb)\n\t\t\t\t\tsoundplay(3, 0, sound_explo2offset, 500, 1);\n' % (c, c, c)), name)
    # Cheats
    if name == 'COLLIDE.CPP':
        s = patch(s, '\t\t\t\t\t\thealth -= sd[count][43];\n',
                  '\t\t\t\t\t\tif (!sys_cheat(CHEAT_GOD)) health -= sd[count][43];  // PORT: cheats\n', name)
    if name == 'MONSTER.CPP':
        s = patch(s, 'void subtractammo(void)\n{\n',
                  'void subtractammo(void)\n{\n\tif (sys_cheat(CHEAT_AMMO)) return;  // PORT: cheats\n', name)
        s = patch(s, '\t\t\t\t\tbombs--;\n', '\t\t\t\t\tif (!sys_cheat(CHEAT_BOMBS)) bombs--;  // PORT: cheats\n', name)
    if name == 'XTERM1.CPP':
        # Minimal HUD: the score and the lives and bombs in the corners are drawn by hud.cpp
        for line in ('\t\tsetsprite((char far *)digits88 + digit * 68, 304 - count * 8, 0, 200, 0);\n',
                     '\t\tsetsprite((char far *)digits88 + digit * 68, 272 - count * 8, 0, 200, 0);\n',
                     '\tsetsprite(spritebuffer + extraanimoffset + (lifeanimcount >> 2) * 148 + 1148, 0, 0, 200, 0);\n',
                     '\tsetsprite((char far *)digits88 + lives * 68, 14, 2, 200, 0);\n',
                     '\tsetsprite(spritebuffer + extraanimoffset + (bombanimcount >> 2) * 148 + 5952, 0, 14, 200, 0);\n',
                     '\tsetsprite((char far *)digits88 + bombs * 68, 14, 16, 200, 0);\n'):
            tabs = line[:len(line) - len(line.lstrip('\t'))]
            s = patch(s, line, tabs + 'if (!sys_hud_minimal()) ' + line.lstrip('\t').rstrip('\n') + '  // PORT: Minimal HUD\n', name)
        s = patch(s, '\t\t\tif (nextpowerup != 0) powerup = nextpowerup;\n',
                  '\t\t\tif (nextpowerup != 0) powerup = nextpowerup;\n\t\t\tsys_cheats_frame();  // PORT: cheats\n', name)
    # the power-ups can be on together with the cheats (sys_power: the one picked up, or a cheat)
    s = re.sub(r'\bpowerup == ([1-4])\b', r'sys_power(\1) /* PORT: cheats */', s)
    s = types(s)
    s = s.replace('i16 carnage_main(i16 argc', 'int carnage_main(int argc')
    if name == 'XTERM1.CPP':
        s = patch(s, 'roomspritebuffer + (u16)graphic[count];', 'roomspritebuffer + (u16)(uintptr_t)graphic[count];  // PORT: offset kept in a pointer', name)
        s = patch(s, 'loadfile("resource.des", resourcepointers, 4800);', 'loadfile("resource.des", (char *)resourcepointers, 4800);', name)
    if 'asm ' in s and name not in ('CARNAGE.H',):
        left = [l for l in s.split('\n') if re.match(r'\s*asm\s', l)]
        if left: sys.exit(f"{name}: inline asm left: {left[:3]}")
    open(os.path.join(out, name), 'w', newline='\n').write(s)
    print('wrote', name)
