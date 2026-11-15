# Rover power hardware record

This record applies to the hardware used for the `add-rover-power-architecture`
change. It is an identification and rating gate, not permission to energize the
3S system. A blank or `not recorded` field blocks powered work that depends on
that rating.

## Record status

**Phase-1 hardware record complete — task 1.1.** Repository evidence
identifies the existing ESP32-WROOM lesson target and photographed HW-627
specimen. The user identifies all three converters as HW-411 modules and
identifies the three intended cells by the marking `INR18650-35E 3400mAh CCC-5
SDI6QRT`; this record treats the `SDI` marking and `INR18650-35E` model as the
Samsung SDI identification. The selected pack-level protection board is the
photographed Daier `Z370*2` 3S BMS. Charging remains outside this activity, and
the pack arrives charged. The camera is deferred and its branch remains
disconnected.
The power wiring is identified as 18 AWG and the meter's 10 A input is reported
as fused. The source holder is identified as a Jessinie four-cell modular 18650
holder with individual KF8500-8.5 screw terminals. The main fuse is an Eaton
Bussmann ATC-5 in a 3M Scotchlok 972-A holder, and the cutoff is a ZF
Electronics KRE2ANA1BBD. The power path otherwise uses soldered 18 AWG wires
and screw terminals. The meter is identified as a UEi DM420, and both motors
are identified against Adafruit product 3777. The companion
[battery-holder and BMS wiring guide](RoverBatteryPackBMSWiring.md) defines the
pack taps, protected output plug, and four-pin JST XH balance connector.

Record information from the actual part, its packaging, and manufacturer or
supplier documentation. Do not copy a rating from a visually similar listing.
Photograph markings and connector orientation before installation. Preserve a
source link or local datasheet for every claimed limit.

## Battery source, protection, and charging

| Item | Exact identification | Ratings needed before use | Current record |
| --- | --- | --- | --- |
| Complete protected pack | Three `INR18650-35E` cells in a Jessinie four-cell modular holder, wired 3S through a Daier `Z370*2` BMS; the fourth bay remains empty | Verify cell polarity, tap order, and protected-output polarity before attaching a load; 12.6 V maximum pack voltage; 5 A external fuse is the binding circuit-current limit | Selected phase-1 source assembly; construction and checks are defined in `RoverBatteryPackBMSWiring.md` |
| Cell type inside pack | User-reported marking: `INR18650-35E 3400mAh CCC-5 SDI6QRT`, treated as Samsung SDI `INR18650-35E` | 3.60 V nominal, 4.20 V charge voltage, minimum 3350 mAh standard-discharge capacity, 8 A maximum continuous discharge, 2.65 V discharge cutoff, and -10 to 60 degrees C discharge range; no loose-cell charging or deliberate limit testing in this activity | Three matching intended specimens with the same reported marking |
| BMS/protection assembly | Daier `Z370*2` 3S 11.1 V nominal / 12.6 V maximum Li-ion protection board with balancing; photographed specimen has `B-`, `B1`, `B2`, `B+`, `P-`, and `P+` pads | Seller-rated 25 A board; this activity does not rely on that figure. The external ATC-5 fuse limits the load path to 5 A. Use only `P+` and `P-` for the protected output. | Selected. Local photographs establish the terminal labels and board population. BMS protection supplements rather than replaces the fuse and cutoff. |
| Charger | Not used in this activity | Pack must arrive charged; remove it from the activity for charging with its appropriate external charging equipment | Explicitly out of scope |
| Main fuse | Eaton Bussmann series `ATC-5`, tan, non-indicating automotive blade fuse | 5 A, 32 V DC, 1 kA interrupt rating; fast-acting | Exact fuse selected; install in the positive conductor ahead of the cutoff |
| Main fuse holder | 3M Scotchlok self-stripping in-line blade-type fuse holder `972-A` | 32 V maximum; 18–14 AWG solid or stranded copper; at 18 AWG, 7.5 A maximum recommended connector current; 105 degrees C maximum operating temperature; 3.7 mm maximum insulation diameter | Suitable for the 12.6 V source, ATC-5 fuse, 5 A protected path, and specified 18 AWG copper wire when installed exactly per the 3M instructions; mount in the positive conductor near the protected pack output |
| Physical cutoff | ZF Electronics `KRE2ANA1BBD`, KR-series maintained SPST ON-OFF rocker | 16 A at 12 V DC or 6 A at 28 V DC; IP65; -25 to 85 degrees C; 4.8 mm (0.187 inch) quick-connect terminals | Exact switch selected; its 28 V DC rating covers the 12.6 V maximum source and its 6 A rating exceeds the planned load while coordinating with the 5 A main fuse |

Do not charge the pack as part of this activity or substitute a bare three-cell
holder for the assumed protected 3S source. If charging becomes necessary,
remove the pack and use charging equipment specified for that pack outside this
procedure.

Component references:

- [Samsung SDI INR18650-35E product specification copy](https://www.batteryspace.com/prod-specs/13103-inr18650-35e.pdf)
- [Eaton Bussmann ATC-5 product page](https://www.eaton.com/us/en-us/skuPage.ATC-5.html)
- [Eaton Bussmann ATC blade-fuse data sheet](https://www.eaton.com/content/dam/eaton/products/electrical-circuit-protection/fuses/bussmann-series-blade-fuses/bus-ele-ds-2009-atc.pdf)
- [3M Scotchlok 972-A fuse-holder data sheet](https://multimedia.3m.com/mws/media/645672O/3m-scotchlok-fuseholder-972-a.pdf)
- [ZF Electronics KRE2ANA1BBD drawing and ratings](https://switches-sensors.zf.com/de/wp-content/uploads/sites/7/2024/09/kre2ana1bbd.Rev_.K.pdf)
- [Jessinie holder matching supplier description](https://www.neweggbusiness.com/yellow-jessinie-90163-0-amp-hours/p/9B-39G-01H0-00MZ6)
- [KEFA KF8500-8.5 terminal reference](https://www.kefaelectronic.com/KF8500-8-5-Barrier-terminal-block-pd40411033.html)
- [JST XH connector series specifications](https://www.jst-mfg.com/product/index.php?lang=en&series=277)
- [UEi DM420 instruction manual](https://www.ueitest.com/ecommerce/site/content/PDFs/DM420/DM420%20MANUAL%20English.pdf)
- [Adafruit product 3777 — TT DC gearbox motor](https://www.adafruit.com/product/3777)
- [Photographed Daier Z370*2 BMS](daier_z370_star_2_bms_01.jpeg)
- [Daier Z370*2 MOSFET close-up](daier_z370_star_2_bms_02_closeup.jpeg)

## Distribution hardware

| Item | Exact identification | Ratings needed before use | Current record |
| --- | --- | --- | --- |
| Cell-holder terminals | Individual `KF8500-8.5` screw terminals integrated into the Jessinie four-cell modular holder | Reference terminal rating: 300 V, 20 A, 22–12 AWG; the 5 A pack fuse is the lower circuit limit | Used for the three cell bays, two series jumpers, and four BMS tap nodes shown in the wiring guide |
| Balance connector | JST XH `XHP-4` four-circuit, 2.50 mm-pitch housing with matching crimp contacts and 22-to-26 AWG stranded wire; exact wire and contact specimens not yet recorded | Direct cell-stack connections ordered `B-`, `B1`, `B2`, `B+`; XH series accepts AWG 30–22 and is rated 3 A with AWG 22, but this connector is limited to balance/sense use | Wiring and voltage checks are defined in `RoverBatteryPackBMSWiring.md`; use is blocked until the exact charger pinout is verified |
| Protected pack output plug | Polarized two-conductor plug, student-selected, with red positive and black negative 18 AWG leads | At least 12.6 V DC, 5 A, and compatible with 18 AWG; shrouded or otherwise protected against reverse connection and accidental contact | Pinout is fixed by the wiring guide: switched/fused `P+` to plug positive; `P-` to plug negative. Record the selected plug on the physical pack label. |
| Main distribution connector or block | Mating protected-pack plug feeding the HW-411 input branches through the defined positive and ground stars | At least 12.6 V DC and 5 A total | Supply-side 18 AWG conductors are soldered into each HW-411 input through-hole and terminate at the existing screw-terminal distribution |
| Bluetooth branch connection | ESP32 breakout-board screw terminals | DC voltage and continuous/peak current | HW-411 output uses through-hole-soldered 18 AWG conductors terminating at the ESP32 breakout-board screw terminals |
| Motor branch connection | Screw terminals feeding the breadboard-mounted HW-627 assembly | DC voltage and continuous/peak current | HW-411 output uses through-hole-soldered 18 AWG conductors terminating at screw terminals associated with the breadboard holding the HW-627 |
| Main positive/negative wire | 18 AWG; insulation, conductor material, and strand construction not recorded | Temperature and current rating for the installed length and bundling | Gauge supplied by user; remaining construction details not recorded |
| Logic-branch wire | 18 AWG power wire | Current rating and acceptable voltage drop | Gauge supplied by user |
| Motor-branch and motor-lead wire | 18 AWG branch wiring; motors retain their supplied 200 mm, 28 AWG leads | Startup-current rating, acceptable voltage drop, flex/strain suitability | Branch-wire gauge supplied by user; integral motor-lead gauge documented by the Adafruit 3777 reference |

Connector and wire ratings must exceed the final protected-circuit limits. A
breadboard power rail or lightweight signal jumper is not a motor-current
distribution component.

The HW-627 may be physically mounted on the breadboard for signal wiring, but
the record does not yet establish whether its supply or motor current passes
through solderless breadboard contacts. Before motor testing, verify that the
screw-terminal path carries motor power directly to the driver wiring rather
than through a breadboard rail or lightweight jumper.

## Measurement equipment

| Item | Exact identification | Ratings needed before use | Current record |
| --- | --- | --- | --- |
| Digital multimeter | UEi Test Instruments `DM420` manual-ranging digital multimeter with the user-confirmed fused 10 A input and its existing leads | For this activity: 40 V DC range, 10 mV resolution, stated accuracy +/-0.5% of reading +/-1 digit; DC-current 10 A range, 10 mA resolution, stated accuracy +/-2.0% of reading +/-5 digits; use the separate `A` and `COM` jacks and start on the highest applicable range | Accepted for these low-voltage bench measurements without a separate fuse or lead inspection gate. The meter has Data Hold but no documented Min/Max capture, so displayed startup maxima are only observed readings. |
| Optional temperature instrument | Manufacturer/model | Measurement range and stated accuracy | Not recorded |

The DM420 manual requires power-off series insertion and removal, the `A` jack
for its 2 A and 10 A ranges, and starting at the highest range when current is
unknown. No additional fuse-part or test-lead identification is required for
this activity.

## LM2596 converter specimens

The user identifies all three converters as identical HW-411 modules. They are
still assigned durable functional names so voltage settings and measurements
cannot be confused.

The photographed specimen in `hw-411-top.jpeg` and `hw-411-bottom.jpeg` has:

- bottom silkscreen `LM2596:DC-DC` and `HW-411`, with clearly marked `IN+`,
  `IN-`, `OUT+`, and `OUT-` pads;
- a 100 uF, 50 V input electrolytic and 220 uF, 35 V output electrolytic;
- a trimmer marked `W103`; and
- a large shielded inductor whose marking appears to be `47R`, although the
  photograph does not resolve that marking confidently.

The converter IC and diode top marks are not legible enough in the supplied
photograph to claim an exact manufacturer or subpart. The user confirms that
the photographed HW-411 construction represents all three converters.

| Assignment | Specimen ID and photographs | Observed markings and population | Documented limits to record | Current record |
| --- | --- | --- | --- | --- |
| LM2596 A — Bluetooth ESP32, 5.0 V | HW-411-A; represented by supplied HW-411 photographs | Identical photographed HW-411 population | Input range, adjustable-output range, continuous/peak output current for the complete module, thermal conditions, polarity | Selected for phase 1; load qualification pending |
| LM2596 B — HW-627 and two motors, initially 4.0 V | HW-411-B; represented by supplied HW-411 photographs | Identical photographed HW-411 population | Same fields, with particular attention to sustained current and thermal derating | Selected for phase 1; load qualification pending |
| LM2596 C — camera ESP32, 5.0 V, phase 2 | HW-411-C; represented by supplied HW-411 photographs | Identical photographed HW-411 population | Same fields | Reserved and electrically disconnected; camera phase deferred |

Until the complete module is identified and tested, the LM2596 IC's nominal
rating is not treated as the module's continuous-current rating.

## Motor driver specimen

| Field | Record |
| --- | --- |
| Module identity | HW-627 specimen photographed in `platformio-esp32-lessons/02-bluetooth-motor-servo-control/photos/hw-627-front.jpeg` and `hw-627-back.jpeg` |
| Driver marking | Texas Instruments logo and `DRV8833` observed on the 16-pin device |
| Edge labels | `IN4`, `IN3`, `GND`, `VCC`, `IN2`, `IN1`, `EEP`, `OUT1`, `OUT2`, `OUT3`, `OUT4`, `ULT` |
| Configuration jumper | `J2` present and photographed open; function remains unverified |
| Visible passives | `472` and `473` resistors; footprints marked `2.2uF`, `0.01uF`, and `10uF` |
| Package/current-limit status | Not resolved. Photographs do not establish the DRV8833 package option, exposed-pad connection, PCB thermal capability, or configured bridge-current regulation |
| Additional markings | User reports no additional HW-627 markings beyond those already photographed and recorded |
| Binding evidence | `platformio-esp32-lessons/02-bluetooth-motor-servo-control/HW-627-INSPECTION.md` |

Powered two-motor work remains bounded by the unresolved module thermal and
current-limit details plus measured behavior. The DRV8833 headline peak rating
is not a complete-module continuous rating.

## Motor specimens

Label the physical motors `MOTOR-A` and `MOTOR-B`; do not exchange them after
individual results are recorded. Both specimens are identified as the same
Adafruit product 3777 TT DC gearbox-motor type with two 200 mm, 28 AWG leads
terminated in 0.1-inch male connectors. Adafruit's bench figures below are
representative measurements from one motor of this type, not measurements of
either installed specimen.

| Field | MOTOR-A | MOTOR-B |
| --- | --- | --- |
| Motor identification | TT DC Gearbox Motor, 1:48 | TT DC Gearbox Motor, 1:48 |
| Manufacturer and exact model/SKU | User identifies specimen as identical to Adafruit product ID `3777` | User identifies specimen as identical to Adafruit product ID `3777` |
| Body, gearbox and label photographs | Not recorded | Not recorded |
| Supplied leads and connector | Two 200 mm, 28 AWG wires with 0.1-inch male connectors | Two 200 mm, 28 AWG wires with 0.1-inch male connectors |
| Documented voltage range | 3–6 V DC | 3–6 V DC |
| Gear ratio | 1:48 | 1:48 |
| Published continuous no-load current | 150 mA +/-10% | 150 mA +/-10% |
| Published minimum operating speed | 90 RPM +/-10% at 3 V; 200 RPM +/-10% at 6 V | Same |
| Published stall torque | 0.4 kg-cm at 3 V; 0.8 kg-cm at 6 V | Same |
| Body dimensions and weight | 70 x 22 x 18 mm; 30.6 g | Same |
| Representative no-load data | 150 mA at 120 RPM and 3 V; 155 mA at 185 RPM and 4.5 V; 160 mA at 250 RPM and 6 V | Same motor-type reference data; specimen measurement pending |
| Representative stall data | 1.1 A at 3 V; 1.2 A at 4.5 V; 1.5 A at 6 V | Same motor-type reference data; specimen measurement pending |
| Factory noise-suppression capacitor | Present according to the user; exact value, type, terminal placement, and condition still require visual inspection | Present according to the user; exact value, type, terminal placement, and condition still require visual inspection |
| Actual no-load current and conditions | Not measured | Not measured |
| Actual startup current | Not measured | Not measured |
| Shaft/gearbox condition before test | Not recorded | Not recorded |

Do not deliberately stall either curriculum specimen to reproduce the supplied
stall figures. At 4.5 V, use 1.2 A per motor and 2.4 A for the two-motor
simultaneous-stall case as planning bounds, while measuring only free-start and
unloaded running behavior. The 0.1-inch connectors may simplify temporary
connections, but this record does not qualify a solderless breadboard power
rail or lightweight signal jumpers for motor or stall current.

## ESP32 boards

| Assignment | Confirmed identity | Ratings and identity still needed |
| --- | --- | --- |
| Bluetooth controller | Actual 30-pin board photographed in `bluetooth-esp32-top.jpeg` and `bluetooth-esp32-bottom.jpeg`; bottom silkscreen reads `ESP32 DEVKITV1`; module shield reads `ESP-32`, `WiFi`, `BT`, and `WiFi+BT SoC Inside`; micro-USB connector plus `EN` and `BOOT` buttons; repository PlatformIO board ID `esp32doit-devkit-v1` | The generic module shield does not expose an exact Espressif WROOM model. U1 appears to be an AMS1117-family regulator and U2 appears to be a Silicon Labs CP2102-family USB/UART device, but the photographs do not resolve their complete top marks confidently. Confirm the exact regulator suffix and documented 5 V/VIN input limits if a hard component rating is needed. |
| Camera controller | Deferred. Exploration and supplied image identify an `ESP32-S3-CAM`-style board with ESP32-S3 N16R8, OV3660 camera, dual USB-C connectors, and header pins marked `5V` and `GND` | Phase 2 remains electrically disconnected; record manufacturer, exact model/revision, module and regulator markings, 5 V input specification, and installed sensor identity before revisiting it |

External 5 V and USB 5 V must not be connected simultaneously unless the exact
board's documented power-path isolation has been verified.

## Task 1.1 completion status

Task 1.1 is complete. The record identifies the selected phase-1 source,
protection, fuse, cutoff, wiring, converter, driver, motor, ESP32, and meter
hardware. The third converter and camera remain explicitly deferred to phase 2.

The external 5 A fuse is the binding pack-current limit. Unverified marketing
limits for the BMS, HW-411 modules, and HW-627 do not authorize operation at
those limits; the staged voltage, current, droop, and temperature checks in the
remaining tasks qualify the assembled system. The output-plug model may be
chosen during assembly, but it must satisfy the polarity and minimum rating in
the distribution table and be recorded on the completed pack label.
