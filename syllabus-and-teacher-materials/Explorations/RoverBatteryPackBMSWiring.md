# Rover 3S battery holder and Daier BMS wiring

This guide wires three charged 18650 cells in the Jessinie four-cell modular
holder to the selected Daier `Z370*2` 3S BMS. It also defines the protected
two-wire output plug and a four-wire 3S balance connector.

This activity installs the balance connector but does not select, connect, or
operate a charger. Work with both pack connectors disconnected and keep the
fourth holder bay empty.

## Parts used

- Jessinie four-cell modular 18650 holder with individual `KF8500-8.5`
  terminals;
- three matching `INR18650-35E` cells;
- Daier `Z370*2` 3S BMS;
- red and black 18 AWG wire;
- Bussmann `ATC-5` 5 A fuse in a 3M `972-A` holder;
- ZF `KRE2ANA1BBD` SPST cutoff switch;
- a polarized two-conductor output plug rated for at least 12.6 V DC and 5 A
  and compatible with 18 AWG wire;
- a genuine JST XH `XHP-4` four-circuit, 2.50 mm-pitch housing with matching
  crimp contacts and 22-to-26 AWG stranded balance wire; and
- an insulating cap or secured parking socket for the balance plug.

## Match the physical holder

Use the holder in the same orientation as the photograph: the four cell bays
run away from you and the eight screw terminals are nearest you.

<img src="battery_holder.jpg" alt="Jessinie four-cell holder with terminals B1 through B4" width="480">

The printed screw-terminal labels, from left to right, are:

```text
Bay:      B1       B2       B3       B4
Screws: B1+ B1-  B2+ B2-  B3+ B3-  B4+ B4-
Use:     CELL     CELL     CELL     EMPTY
```

Use holder bays `B1`, `B2`, and `B3`. Leave holder bay `B4` empty and leave
both of its screw terminals unconnected. In each used bay, install the cell as
shown by the molded polarity: its positive end is nearest the screw terminals
and its negative end is away from them.

### Two sets of similar names

The holder and BMS both use labels containing `B1` and `B2`, but those labels
do not mean the same thing. This guide therefore always includes the device
name:

- `HOLDER B1+` means the positive screw terminal for holder bay B1.
- `BMS B1` means the one-cell sense pad on the protection board.
- `HOLDER B2+` means the positive screw terminal for holder bay B2.
- `BMS B2` means the two-cell sense pad on the protection board.

In this layout, `BMS B1` intentionally connects at the holder B2/B3 junction,
and `BMS B2` intentionally connects at the holder B1/B2 junction. Do not match
them by name or shorten these labels while assembling the pack.

## Identify the BMS pads

On the photographed board, with the component side upright as shown in the
[Daier BMS photograph](daier_z370_star_2_bms_01.jpeg), the silkscreen positions
are:

```text
        B2                                      B+

                                              P+
                                              P-

        B-                                      B1
```

Board rotation does not change a pad's function. Follow the printed label next
to the actual pad, not its remembered position.

## Holder-to-BMS connections

Make these connections with all four holder bays empty:

| Connection | What to do |
| --- | --- |
| Pack positive | Connect `BMS B+` to `HOLDER B1+`. |
| Two-cell junction | Jumper `HOLDER B1-` to `HOLDER B2+`. Connect `BMS B2` to this same junction. |
| One-cell junction | Jumper `HOLDER B2-` to `HOLDER B3+`. Connect `BMS B1` to this same junction. |
| Pack negative | Connect `BMS B-` to `HOLDER B3-`. |
| Unused bay | Leave `HOLDER B4+` and `HOLDER B4-` unconnected. |

Here is the same wiring in the holder's physical left-to-right order. Every
`B1+` through `B3-` label in this diagram is a holder screw-terminal label:

```text
          BAY B1       BAY B2       BAY B3
          [+ cell -]   [+ cell -]   [+ cell -]

BMS B+ -> B1+ B1- == B2+ B2- == B3+ B3- <- BMS B-
                 |            |
               BMS B2       BMS B1

HOLDER B4+ and B4-: no connections
```

The expected cumulative voltages, measured relative to `BMS B-`, are one
cell at `BMS B1`, two cells at `BMS B2`, and all three cells at `BMS B+`.
Do not connect either BMS sense pad to a holder terminal of the wrong
polarity.

Do not connect the rover load to `B+` or `B-`. Those pads are on the raw cell
side of the protection board.

## 3S balance connector

Use a four-pin JST XH connector with recessed female contacts on the pack
side. The wires run directly to the four cell-stack nodes; they do not pass
through the BMS output MOSFETs, ATC-5 fuse, or cutoff switch.

The photograph below shows the **wire-entry side**, not the mating or pin side.
In this view, number the cavities from left to right, beginning with the black
raw-negative wire. Do not mirror this order when inserting the crimp contacts.

<img src="JST_XH_4_pin_annotated.png" alt="Annotated wire-entry side of a four-pin JST XH 3S balance plug: pin 1 black B-minus, pin 2 blue B1, pin 3 grey B2, and pin 4 red B-plus" width="480">

Verify that the intended charger or balance adapter uses the same
negative-to-positive order before mating the connectors. Do not infer the
pinout from latch orientation alone.

| JST XH pin | Wire | Connect to holder | Same electrical node as |
| ---: | --- | --- | --- |
| 1 | Black | `HOLDER B3-` | `BMS B-`; raw pack negative |
| 2 | Blue | `HOLDER B3+` / `HOLDER B2-` junction | `BMS B1`; one-cell tap |
| 3 | Grey | `HOLDER B2+` / `HOLDER B1-` junction | `BMS B2`; two-cell tap |
| 4 | Red | `HOLDER B1+` | `BMS B+`; raw pack positive |

This harness uses **grey for pin 3** in place of the yellow wire commonly
found in preassembled 3S balance leads. Follow the pin number and electrical
node, not a generic color convention.

The electrical order is:

```text
JST pin:    1       2       3       4
BMS node:   B-      B1      B2      B+
Voltage:    0 V     1 cell  2 cells 3 cells

Holder:     B3-  B3+/B2-  B2+/B1-  B1+
```

Attach the four balance wires at the holder screw-terminal nodes, not by
stacking another mechanically loaded cable onto the BMS pads. Keep the harness
short, strain-relieve it, and insulate every conductor. Cap or park the plug
whenever it is not connected to a charger or measurement adapter. A short
between adjacent balance pins directly shorts one cell and is not cleared by
the ATC-5 output fuse.

Before connecting any charger, use a protected measurement adapter or probes
that cannot bridge neighboring pins. With the meter black lead on pin 1, the
cumulative voltage must increase at every successive pin:

| Voltage check | Expected result |
| --- | --- |
| Pin 2 to pin 1 | Cell in holder bay B3 |
| Pin 3 to pin 1 | Cells in holder bays B3 + B2 |
| Pin 4 to pin 1 | All three cells; no more than 12.60 V |
| Each adjacent pair: 2–1, 3–2, 4–3 | One positive cell voltage each |

This is a balance/sense connector, not a rover-power connector. Do not power a
load through it. Many hobby balance chargers require both their main charge
leads and the XH balance plug. Follow the exact charger's instructions; do not
assume charge current should pass through these small balance wires. Charger
selection and charging operation remain outside this activity.

## Protected output plug

Wire the output harness as follows:

```text
BMS P+ -- red 18 AWG
  |
  +-- ATC-5 fuse
        |
        +-- cutoff switch
              |
              +-- plug positive

BMS P- -- black 18 AWG -- plug negative
```

Use a polarized plug and mark its positive pin on both mating halves. Use the
mating half with recessed, non-touchable contacts on the battery-pack side.
Place the fuse close to the BMS/pack end of the positive lead. The cutoff must
interrupt the positive lead before it reaches the plug. Insulate and
strain-relieve every connection so the plug leads cannot pull on the BMS pads.

`P+` and `P-` are the only pack output terminals used by the rover. Never make
a second output connection directly to `B+` or `B-`, because that would bypass
the BMS protection path.

## Assembly and voltage-check sequence

1. Remove all cells and disconnect the output plug from every load. Remove the
   ATC-5 fuse and leave the cutoff open.
2. Orient the holder like the photograph. Confirm that the terminal labels
   read `B1+ B1-`, `B2+ B2-`, `B3+ B3-`, and `B4+ B4-` from left to right.
3. Mark holder bays B1, B2, and B3 as used. Mark holder bay B4 as empty.
4. Install the first series jumper from `HOLDER B1-` to `HOLDER B2+`.
5. Install the second series jumper from `HOLDER B2-` to `HOLDER B3+`.
6. Connect `BMS B-`, `BMS B1`, `BMS B2`, and `BMS B+` using the table above.
7. With the holder empty, hold the balance plug in the photographed wire-entry
   orientation. Insert black, blue, grey, and red into pins 1 through 4,
   respectively, using the table above. Cap the connector after inspection.
8. Build the `P+`/`P-` output harness, including the fuse holder, cutoff, and
   polarized plug. Keep the fuse removed.
9. With the holder still empty, inspect for loose strands, accidental bridges,
   reversed labels, and uninsulated conductors.
10. Measure and record each cell by itself. Confirm its positive terminal and
   that no cell exceeds 4.20 V. Do not use a damaged or reversed cell.
11. Begin at pack negative: insert a cell into holder bay B3, following the
    molded `+` and `-` marks. Measure `BMS B1` relative to `BMS B-`; it must
    equal that cell's measured voltage with positive polarity. Confirm JST pin
    2 relative to pin 1 gives the same positive voltage.
12. Insert a cell into holder bay B2. Measure `BMS B2` relative to `BMS B-`;
    it must equal the sum of the cells in holder bays B3 and B2. Also verify
    that `BMS B2` relative to `BMS B1` equals the bay-B2 cell voltage. Confirm
    JST pin 3 relative to pin 1 gives the same two-cell sum.
13. Insert a cell into holder bay B1. Measure `BMS B+` relative to `BMS B-`;
    it must equal the sum of all three cells and must not exceed 12.60 V.
    Verify that `BMS B+` relative to `BMS B2` equals the bay-B1 cell voltage.
    Confirm JST pin 4 relative to pin 1 gives the same full-pack voltage.
14. Verify all four balance-connector checks in the table above, then cap the
    balance connector.
15. With the cutoff still open, install the ATC-5 fuse. Confirm plug polarity
    before connecting any load.
16. Close the cutoff only for the protected-output check. Measure plug positive
    relative to plug negative. After BMS activation, it should have positive
    polarity and approximately match the `B+` to `B-` pack voltage. Open the
    cutoff again immediately after the check.

Record the cumulative readings:

| Checkpoint | Expected relationship | Measured voltage |
| --- | --- | ---: |
| `BMS B1` to `BMS B-` | Cell in holder bay B3 | ___ V |
| `BMS B2` to `BMS B-` | Cells in holder bays B3 + B2 | ___ V |
| `BMS B+` to `BMS B-` | All three cells; no more than 12.60 V | ___ V |
| JST pin 2 to pin 1 | Same as `BMS B1` to `BMS B-` | ___ V |
| JST pin 3 to pin 1 | Same as `BMS B2` to `BMS B-` | ___ V |
| JST pin 4 to pin 1 | Same as `BMS B+` to `BMS B-` | ___ V |
| Plug `+` to plug `-`, cutoff closed | Approximately the full-pack value | ___ V |

Stop immediately if any cumulative voltage decreases when the next cell is
inserted, has negative polarity, does not equal the expected cell-voltage sum,
or if a wire, cell, holder contact, or BMS becomes warm.

## BMS activation boundary

This Daier board may keep `P+`/`P-` inactive until it receives its specified
initial charge/activation. A zero output reading after correct tap voltages does
not justify bypassing the board. Do not momentarily bridge `B+` to `P+`, `B-` to
`P-`, or connect raw cells to the protected output plug. If activation is
required, stop and use the BMS vendor's procedure with a proper current-limited
3S Li-ion charger outside this no-charging activity.

## Finished-pack labels

Attach labels that remain visible after installation:

- `3S Li-ion: 11.1 V nominal, 12.6 V maximum`;
- `5 A external fuse`;
- output-plug positive and negative polarity;
- `3S BALANCE ONLY`, plus JST pins `1: B-`, `2: B1`, `3: B2`, and `4: B+`;
- `HOLDER B1 USED`, `HOLDER B2 USED`, `HOLDER B3 USED`, and
  `HOLDER B4 EMPTY`; and
- `LOAD ONLY THROUGH P+ / P-`.
