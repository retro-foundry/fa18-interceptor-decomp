"""A bot for the practice flight (menu option 4, "TRAINING: PRACTICE MANEUVERS").

It drives the lockstep peer (fa18_native --lockstep --menu) itself: it grants the main loop's iterations, presses the menu key, and in
flight reads the player's and the lead aircraft's records from the original address space (the "ram" command), then holds the
cursor keys and the throttle keys to follow the lead and presses the trigger when the game asks for it.
  python3 tools/native/practice_bot.py --peer build/linux32-lockstep-clang/native/fa18_native --adf ../local/media/fa18-original.adf
"""
import argparse, os, struct, subprocess, sys, tempfile

W, H = 320, 256
UP, DOWN, RIGHT, LEFT = 273, 274, 275, 276      # SDL1 key codes the peer takes (cursor keys)
THROTTLE_UP, THROTTLE_DOWN, TRIGGER = 61, 45, 13
PLAYER = 0xC46184
RECORD = 0x200
FLIGHT_STEP = 2100

class Peer:
    def __init__(self, args):
        cmd = [args.peer, '--lockstep', '--menu', '--adf', args.adf, '--save-dir', args.save_dir]
        self.p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
        self.step_no = 0
        self.pending = []
        self.keys = {}
    def read(self, n):
        data = b''
        while len(data) < n:
            chunk = self.p.stdout.read(n - len(data))
            if not chunk: raise EOFError('the peer closed its output')
            data += chunk
        return data
    def line(self):
        out = b''
        while not out.endswith(b'\n'): out += self.read(1)
        return out.decode()
    def send(self, *lines):
        self.p.stdin.write(('\n'.join(lines) + '\n').encode())
    def frame(self):
        header = self.line().split()
        return self.read(W * H * 3)
    def step(self, updates=0):
        lines = list(self.pending); self.pending = []
        if updates: lines.append('update %d' % updates)
        lines.append('step')
        self.send(*lines)
        self.frame()
        self.step_no += 1
    def key(self, code, down):
        self.pending.append('key %d %d' % (code, 1 if down else 0))
    def hold(self, code, want):
        if self.keys.get(code, False) != want:
            self.key(code, want); self.keys[code] = want
    def ram(self, address, length):
        self.send('ram %x %d' % (address, length))
        header = self.line()
        return self.read(length)

def record(raw):
    u16 = lambda o: struct.unpack_from('<H', raw, o)[0]
    s16 = lambda o: struct.unpack_from('<h', raw, o)[0]
    s32 = lambda o: struct.unpack_from('<i', raw, o)[0]
    return dict(head=u16(0), state=raw[4], x=s32(0x14), y=s32(0x18), z=s32(0x1c), pitch=s16(0x66), heading=u16(0x68), roll=s16(0x6a),
                target_speed=u16(0x6c), speed=u16(0x6e), kind=raw[0x62], f7c=raw[0x7c], flags=raw[1], controls=raw[0x65])

def signed(angle):
    """An angle in 1/80 degree (28800 a turn) as -14400..14399."""
    return (angle + 14400) % 28800 - 14400

TARGET_ALT = 12000
LEAD_RECORD = 4      # the lead aircraft's control record (kind $10)
state = {'phase': 'takeoff', 'gear_up': False}

def pitch_to(peer, me, target, dead=250):
    err = signed(me['pitch']) - target     # nose up is negative: err > 0 means the nose is lower than wanted
    peer.hold(DOWN, err > dead)            # the DOWN arrow pulls the nose up
    peer.hold(UP, err < -dead)

def roll_to(peer, me, target, dead=300):
    err = signed(me['roll']) - target
    peer.hold(RIGHT, err > dead)
    peer.hold(LEFT, err < -dead)

def control(peer, me, args):
    alt = me['y'] >> 8
    speed = me['speed']
    peer.hold(THROTTLE_UP, True)
    if state['phase'] == 'takeoff':
        roll_to(peer, me, 0)
        if speed > 2000: pitch_to(peer, me, -1200)
        else: pitch_to(peer, me, 0)
        if alt > 150: state['phase'] = 'climb'
    elif state['phase'] == 'climb':
        if not state['gear_up']:
            peer.key(103, True); peer.key(103, False); state['gear_up'] = True    # G: the gear
        roll_to(peer, me, 0)
        pitch_to(peer, me, -1200 if alt < TARGET_ALT - 800 else -300)
        if alt >= TARGET_ALT - 200: state['phase'] = 'level'
    else:
        # follow the leader (control record 4): its altitude, heading and speed
        lead = record(peer.ram(PLAYER + LEAD_RECORD * RECORD, 0x100))
        herr = signed(lead['heading'] - me['heading'])
        roll_to(peer, me, max(-4800, min(4800, herr)) if abs(herr) > 300 else 0)
        pitch_to(peer, me, max(-600, min(600, (alt - (lead['y'] >> 8)) * 2)))
        peer.hold(THROTTLE_UP, speed < lead['speed'])
        peer.hold(THROTTLE_DOWN, speed > lead['speed'] + 200)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--peer', required=True)
    ap.add_argument('--adf', required=True)
    ap.add_argument('--save-dir', default=tempfile.mkdtemp(prefix='bot-save-'))
    ap.add_argument('--steps', type=int, default=6000)
    ap.add_argument('--log', type=int, default=0, help='print telemetry every N decisions')
    args = ap.parse_args()
    peer = Peer(args)
    peer.send('inject ffffffd 00')
    # the menu: six iterations a frame as the original runs them, the key at step 150
    while peer.step_no < 160:
        if peer.step_no == 150: peer.key(52, True)
        if peer.step_no == 153: peer.key(52, False)
        peer.step(6)
    in_flight = False
    decisions = 0
    gear_up = False
    for _ in range(args.steps):
        if peer.step_no >= FLIGHT_STEP: in_flight = True   # the practice flight starts about frame 2000 with the menu's pacing
        if not in_flight:
            peer.step(6)
            continue
        if peer.step_no % 7:       # in flight the original makes one iteration every 7 frames
            peer.step(0); continue
        me = record(peer.ram(PLAYER, 0x100))
        decisions += 1
        control(peer, me, args)
        if state['phase'] == 'level' and decisions % 30 == 0:
            peer.key(TRIGGER, True); peer.key(TRIGGER, False)    # answers the maneuver prompt (the message cycles $2E..$34)
        if os.environ.get('LEAD') and state['phase'] == 'level' and decisions % 5 == 0:
            msg = struct.unpack('<H', peer.ram(0xC45ADE, 2))[0]
            r4 = record(peer.ram(PLAYER + 4 * RECORD, 0x100))
            print('rec4', peer.step_no, 'msg %04x' % msg, 'd(x,y,z)=(%d,%d,%d) hdg %d pitch %d roll %d spd %d head %04x' % ((r4['x'] - me['x']) >> 8, (r4['y'] - me['y']) >> 8, (r4['z'] - me['z']) >> 8, r4['heading'], signed(r4['pitch']), signed(r4['roll']), r4['speed'], r4['head']), flush=True)
            if False and decisions % 30 == 5: print('records', [(i, hex(r['kind']), hex(r['head']), r['speed'], r['y'] >> 8) for i in range(0, 8) for r in [record(peer.ram(PLAYER + i * RECORD, 0x100))] if r['head']], flush=True)
            msg = struct.unpack('<H', peer.ram(0xC45ADE, 2))[0]
        if args.log and decisions % args.log == 0:
            print('step', peer.step_no, 'spd %d alt %d pitch %d roll %d hdg %d' % (me['speed'], me['y'] >> 8, signed(me['pitch']), signed(me['roll']), me['heading']), flush=True)
        peer.step(1)
    peer.send('quit')

if __name__ == '__main__':
    main()
