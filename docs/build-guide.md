# Build guide

**English** · [Français](build-guide.fr.md)

Start with every [part printed](../hardware/README.md#printing), the converter [soldered and measured](../hardware/README.md#wiring), each module tested with `test-modules`, and the [firmware flashed](../firmware/README.md). Label the eight servos: L1 to L4, R1 to R4.

Steps 1 to 8 do not need the cover: they can be done while it prints.

## 1. Hip servos

<img src="images/step-01.jpg" width="60%" alt="Hip servos">

1. Start with **L1**, front left. The front is the rounded side with the two fang hollows.
2. Pass its plug and the whole cable **through the window**, from the outside in.
3. Lower the servo into its pocket, **shaft towards the end of the robot**, and fit two M2x6 screws.
4. Do the same for **L2** (rear left), **R1** (front right) and **R2** (rear right).

**Good when:** All four shafts point up and all four cables are inside the shell.

## 2. Servo board

<img src="images/step-02.jpg" width="60%" alt="Servo board">

1. Plug the **Grove** cable into the board now: your hand will not fit later.
2. Lower the board flat onto its two pins, **orange terminal towards the front**.
3. Add the clamp and its M2x6 screw.

**Good when:** The board does not move and the servo pins face up.

## 3. Converter

<img src="images/step-03.jpg" width="60%" alt="Converter">

1. On the table, slide the converter into its cradle, **solder joints at the top**, until it clicks.
2. Set the cradle on its two posts, **solder joints facing the servo board**, and fit two M2x6 screws.

**Good when:** The converter stays put when you push it with a finger.

## 4. Switch and battery plug

<img src="images/step-04.jpg" width="60%" alt="Switch and battery plug">

1. Lower the switch into the rear slot, **collar outside**. Set it to **O**.
2. Drop the robot's battery plug through the square hole at the rear right. It comes out in the battery bay.

**Good when:** You can see the plug when you turn the shell over.

## 5. The eight servo plugs

<img src="images/step-05.jpg" width="60%" alt="The eight servo plugs">

1. Lay each foot cable in the open notch on its side: L3 and L4 left, R3 and R4 right. Keep about **12 cm** outside for each foot.
2. Plug in CH0 to CH7: **R1, R2, L1, L2, R4, R3, L3, L4**. Brown wire on the G side.
3. **Keep the space between the four Atom posts as empty as you can.** It is tight: this was the hardest part of the first build.

**Good when:** All plugs sit at the same level and no cable rises above the edges.

## 6. Screen and Atom

<img src="images/step-06.jpg" width="60%" alt="Screen and Atom">

1. Connect the four screen wires ([table](../hardware/README.md#wiring)).
2. Slide the screen into the two front rails, **glass to the front, pins at the top**.
3. Put the Atom in its bridge, plug the Grove cable into it, then set the bridge on its posts, **USB towards the rear**. Fit two M2x6 screws on the right.

**Good when:** The Atom sits flat and no wire is trapped under the bridge.

## 7. Battery and hatch

<img src="images/step-07.jpg" width="60%" alt="Battery and hatch">

1. Switch on **O**, USB unplugged.
2. Glue the robot's plug flat on the belly, next to the bay: opening to the front, wires to the rear. **One tiny drop in the middle**, away from the opening. Let it dry.
3. Put the battery in, wires towards the rear, and connect it: **red to red, black to black**.
4. Hook the two front tabs of the hatch, close the rear without pushing, and fit one M2x6 screw.

**Good when:** The hatch closes without force and nothing presses on the battery.

## 8. First test, cover off

<img src="images/step-08.jpg" width="60%" alt="First test, cover off">

1. Leave the shafts free, then set the switch to **I**. The face appears.
2. Join the robot's Wi-Fi and press **Se coucher** (Rest). The eight servos move to the middle.
3. Switch back to **O**. From now on, do not turn the shafts by hand.

**Good when:** The face shows and all eight servos answered. A smell, heat or a restart loop means switch off and unplug the battery at once.

## 9. Eyes, spots and fangs

<img src="images/step-09.jpg" width="60%" alt="Eyes, spots and fangs">

1. Try every part dry in its hollow first.
2. Glue each one with **one tiny drop** and hold it for ten seconds. Eyes and spots go on the cover, fangs on the shell.
3. Let it dry for ten minutes **away from the screen**: the fumes can fog the glass.

**Good when:** Everything sits flat in its hollow.

## 10. Cover

<img src="images/step-10.jpg" width="60%" alt="Cover">

1. Push the cables inwards and lower the cover **straight down**. It must touch the shell all around without force.
2. On one side, remove the **two middle servo screws**. Place the clamp with its lip on the white edge and the foot cables in its passage.
3. Put the screws back over the clamp, M2x8 if you have them, tightening each in turn. Repeat on the other side.

**Good when:** Pull the cover gently: nothing moves. Never use the screws to close a gap, a cable is trapped.

## 11. Legs

<img src="images/step-11.jpg" width="60%" alt="Legs">

1. Prepare the 8 leg parts first, with their servo horns and foot servos, as in the [original guide](https://github.com/dorianborian/sesame-robot/blob/main/docs/build-guide/README.md).
2. Switch on, press **Se coucher** (Rest), switch off.
3. Press each shoulder on, **square to the body**, then each foot, **level and pointing outwards**. L3 goes with L1, L4 with L2, R3 with R1, R4 with R2.
4. Between two notches? Pick the one that turns the shoulder **outwards**.

**Good when:** From above, the legs draw a straight H.

## 12. Stand, then the last screws

<img src="images/step-12.jpg" width="60%" alt="Stand, then the last screws">

1. Set the robot on a box, **legs in the air**. Press Se coucher (Rest), then **Debout** (Stand).
2. A leg is one notch off? Switch off and move it.
3. Switch off **while standing**, then fit the eight screws in the middle of the shafts. In Rest, the foot screws are hidden.
4. Put it on the table and press Debout.

**Good when:** The spider stands on its own and no servo keeps buzzing.

## 13. Charging

<img src="images/step-13.jpg" width="60%" alt="Charging">

1. Switch on **O**. Remove the hatch screw and open the rear.
2. Hold the glued plug and pull the battery plug **by the plastic**, never by the wires.
3. Take the battery out and charge it on its own charger. Stay in the room.

**Good when:** One screw to open, one screw to close. If a battery swells, heats up or smells, stop using it.
