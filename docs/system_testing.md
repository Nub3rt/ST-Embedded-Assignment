# Unit testing observations

### General notes:

Dimensions are always in the order: `length x width x height`.

The system is powered on by two different ways: an outlet with a latched action switch controls the conveyor belt, while the sensors, lamps, presence LED, and servos are controlled by the microcontroller powered through the laptop. This means that the conveyor belt is powered on and off independently.

The microcontroller always resets on a new terminal session.

The controller sometimes detects an 'other' colored object at startup at time=1. No amount of resetting helped this. Perhaps an error with the start-up sequence. This seemed to happen randomly. **This can be seen in multiple logs, do not mix them up with genuine results while evaluating results!**

When the conveyor belt is running, and the microcontroller is restarted, the last (blue) servo sometimes moves to one of it's extremes before returning to normal position. In one case all three went mayhem.

When multiple servos need to be driven almost at the same time, they lock out eachother for so long that this can cause one to miss the block it's supposed to push off. See TC-12.

## Planned test cases

### TC-01

> **✓ PASSED**

Belt runs, servos in correct position and don't move, presence LED off, color LEDs on, startup message can be seen.

### TC-02

> **✓ PASSED**

No information about total length of belt, measuring over 30 cm. Software self reports speed of 50 mm/s.
```
BELT: step_rate=1613 Hz, mm_per_pulse=0.31 mm, belt=50 mm/s
DIST: D1=120mm D2=240mm D3=360mm
```
Runs:
- 5.93 s
- 5.80 s
- 5.81 s
- 5.93 s
- 5.82 s

### TC-03

> **✓ PASSED**

Object dimensions: 15 x 60 x 20 mm

Presence LED shines, and the correct servo knocks off the object at the correct time.

### TC-04

> **✓ PASSED**

Object dimensions: 30 x 30 x 30 mm

Presence LED shines, and the correct servo knocks off the object at the correct time.

### TC-05

> **✓ PASSED**

Object dimensions: 30 x 30 x 30 mm

Presence LED shines, and the correct servo knocks off the object at the correct time.

### TC-06

> **✓ PASSED**

Object dimensions:
- Red: 60 x 15 x 20 mm
- Green: 60 x 30 x 20-25 mm
- Blue: 60 x 30 x 40 mm

Presence LED shines correctly, classified colors correctly, servos don't move, none gets pushed off.

### TC-07

> **✓ PASSED**

Object dimensions:
- Yellow: 30 x 15 x 20 mm
- White: 30 x 40 x 40 mm
- Black/gray: 60 x 15 x 40 mm

Presence LED shines correctly, classified all as other, servos don't move, none gets pushed off.

### TC-08

> **✗ FAILED**

Closest matches were:
- Green: 55 x 30 x 30 mm
- Blue: 48 x 30 x 40 mm

None were pushed off. Reported lengths: 64 mm & 59 mm

**General observation**: objects are measured longer than their actual size.

### TC-09

> **✓ PASSED\***

LED correctly turns on and off.

> Note: only checked with eye, not video.

### TC-10

> **✓ PASSED**

Object dimensions:
- 15 x 30 x 20 mm
- 15 x 60 x 20 mm

Both blocks successfully pushed off.

> Note: in logs, the test is done twice, for the second time they are even closer to each other.

### TC-11a

> Note: this version uses two objects, both red, that are together shorter than 50 mm.

> **✗ FAILED?**

Object dimensions:
- 15 x 30 x 20 mm
- 15 x 60 x 20 mm

The system pushed off the two at the same time at red.

### TC-11b

> Note: this version uses two objects, first red, second blue, that are together shorter than 50 mm.

> **✗ FAILED?**

Object dimensions:
- 15 x 30 x 20 mm
- 15 x 30 x 30 mm

The system pushed off the two at the same time at blue.

### TC-11c

> Note: this version uses two small objects, first red, second green, that are together longer than 50 mm.

> **✓ PASSED?**

Object dimensions:
- 30 x 30 x 20 mm
- 30 x 30 x 30 mm

Nothing was pushed off.

### TC-12

> **✓ PASSED, but unrelated error detected!**

Sorting was correct and blocks were pushed off at the correct time.

> **Error detected**
>
> When blue, green, and red blocks that should be pushed reached their drop-off point at the same time, there was so much delay between servo movements, that only one of them were actually pushed off, the other motions missed.

> Note: the test was only ran for ~90 seconds.

### TC-13

> **✓ PASSED**

No wrong push, and after some time diversions were refused. After some time, the system started pushing again.

> Note: the test was only ran for ~80 seconds.

### TC-14

> **✓ PASSED**

Both were pushed at the correct point.

### TC-15

> **✓ PASSED**

Correct amount of blocks and colors detected.

> Note: the test was only ran with 10 blocks.

### TC-16

> **✓ PASSED**

With the lights turned off, red brick was marked as 'ambiguous' and a fault.

### TC-17

Skipped, not enough time to execute.

### TC-18

> **✗ FAILED**

Both blocks were pushed off.

### TC-19

> **✓ PASSED**

Nothing happened, but the short red after was processed correctly.

### TC-20

Skipped, not enough time to execute.

## Exploratory tests

### EX-01

> **✗ FAILED**

Yellow object was first detected as RED and then as OTHER.
