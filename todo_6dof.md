# Firmware update for the 6-DOF arm

The DAST-1 arm was redesigned from 5 to 6 joints. The host side (ROS 2, repo
[dast_1](https://github.com/amirhpd/dast_1), `src/controller/src/hw_interface.cpp`) is already
updated and now sends **6** values. This firmware still handles 5, so the real robot does not
work until this file is done.

Everything to change is in `src/main.cpp`.

## What the host does now (do not change this side)

- **Command:** one burst of 6 comma-separated **integer degrees**, no terminator, e.g.
  `0,10,-20,0,45,-30`. Order is joint_1 … joint_6. Every joint is limited to −90..90.
- **Feedback:** the host reads a line starting with `F` followed by comma-separated degrees and
  converts them to radians. It uses as many values as it gets, up to 6, so the line must now carry
  **6** values: `F<j1>,<j2>,<j3>,<j4>,<j5>,<j6>`. `Serial.println` (with `\r\n`) is fine.
- **Home pose:** on activation the host *assumes* every joint is at **0°** (the arm points straight
  up), and it receives no feedback until after the first move. So the boot pose in the firmware
  must be joint angle 0 for all six joints, or the first trajectory starts from a wrong position.
- Port `/dev/ttyACM0`, 115200 baud (unchanged).

## New drive train (from dast_1 `mechlint.yaml`)

| Joint | Servo | Supply |
|---|---|---|
| joint_1 | DS3240 | 6 V |
| joint_2 | DS51150 | 12 V (own rail) |
| joint_3 | DS51150 | 12 V (own rail) |
| joint_4 | MG996R | 6 V |
| joint_5 | MG996R | 6 V |
| joint_6 | MG996R (new) | 6 V |

## Tasks

1. **Add a sixth servo.** Add `JOINT_6_PIN`, `Servo joint_6`, attach it in `setup()`.
   Pins 12..8 are joints 1–5 and 7, 6, 5 are taken by the gripper, so use a free pin, e.g. **4**.
   **Ask the user which pin joint_6 is actually wired to** before choosing.

2. **Accept 6 fields.** In `loop()`, change `joint_commands.size() == 5` to `== 6`, build a
   6-element `goals[]` and `motors[]`, and add joint_6 to the feedback string (6 values).

3. **Set the boot pose to joint angle 0 for every joint.** `JOINT_*_START` are raw servo angles
   for the *old* home pose (90, 90, 0, 175, 90 = old ROS home `{0, 0, 90°, 85°, 0}`). Replace them so
   that each servo boots to the raw angle that its `corrector()` mapping gives for a 0° command
   (`corrector(0, a, b) + 90`). Best: define the home in joint degrees once and send it through
   the same mapping function as `loop()` uses, so boot pose and command mapping can never disagree.

4. **Refactor the per-joint code into arrays and a loop.** `motors_init()`, `reach_goal()` and the
   mapping in `loop()` repeat one block per joint. Use a `NUM_JOINTS = 6` constant and arrays for
   pins, servos, start angles and calibration `(a, b)` pairs. This makes step 2 a one-line change
   next time.

5. **Recheck the calibration (`corrector` a/b values).** The current values (joint_2 scaled by
   0.7222 with −5 offset, joint_3 inverted) were tuned for the old mechanics and the old servos.
   Keep them as placeholders, but tell the user each joint needs to be re-calibrated on the new arm
   (direction and zero offset). joint_6 starts at `a = 1.0, b = 0.0`.

6. **Check the servo travel range before trusting `Servo.write(0..180)`.** `write()` maps 0..180 to a
   fixed pulse range. The DS3240 and DS51150 come in different travel variants (e.g. 180° and 270°);
   on a 270° servo, `write(90 + x)` does not move x degrees. **Ask the user which variant is
   installed.** If any joint is not 180°, switch that joint to `writeMicroseconds()` with a
   per-joint pulse-per-degree calibration.

7. **Update `CLAUDE.md`** of this repo: 6 servos and their pins, 6-field protocol, new boot pose,
   new drive train.

## Hardware notes to flag to the user (not code)

- The DS51150s need their own 12 V supply; grounds of all supplies and the Nano must be shared.
- The Nano 33 BLE uses **3.3 V** logic. Confirm the DS3240/DS51150 accept a 3.3 V signal, or add a
  level shifter.
- At boot, `motors_init()` jumps each servo straight to its start angle. With the heavy
  DS51150 joints that can be a violent move. Consider leaving it as is, but mention it.

## How to verify

1. `pio run`: it must build without errors.
2. Flash (`pio run -t upload`). The arm should go to the straight-up pose on boot.
3. `pio device monitor`, send `0,0,0,0,0,0`: no movement, reply `F0,0,0,0,0,0`.
4. Send `10,0,0,0,0,0`, then each joint in turn: only that joint moves, in the expected direction.
5. Send a 5-field command: it must be ignored.
6. Host side test (in dast_1): `ros2 launch startup run_robot.launch.py`, then
   `ros2 run moveit interface_angle 10 0 0 0 0 0`.
