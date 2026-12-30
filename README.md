# Dart throw calculator

A phone-friendly calculator that works out the angle to throw a dart at, with air drag and wind included.

## What it does

- Takes the dart's weight, barrel width and flight size
- Takes distance, throwing speed, release height, target height, and wind speed and direction
- Shows the release angle and how far above or beside the target to point
- Animates the flight path and shows what would make you miss
- Tilt guide: uses the phone's gyro sensor to show when you are holding the right angle
- Estimates your throwing speed from your farthest throw

## Run it

There is no build step. Serve the folder and open it in a browser:

```
python3 -m http.server 8000
```

Then go to http://localhost:8000. Opening `index.html` directly also works, but without offline support.

To host it on GitHub Pages: Settings > Pages > Deploy from a branch > `main`, folder `/ (root)`. On a free GitHub plan the repository has to be public for this.

## Standalone device

The [`stick`](stick/) folder has a version that runs by itself on an M5StickC Plus2, with its own gyro and screen. No phone needed.

## How the calculation works

The flight is simulated in 0.005 second steps with gravity (9.81 m/s²) and drag:

```
drag deceleration = 0.5 x air density x drag area x airspeed² / mass
```

Airspeed is the dart's speed relative to the wind. The app tries a range of angles, then narrows in on the one that passes through the target. In a side wind it also adjusts the sideways aim.

Drag areas are estimates for typical darts, and the model assumes the flights keep the dart in line with the airflow. Treat results as a starting point.

## Tilt guide

Needs a phone browser and an HTTPS address (GitHub Pages is fine). It reads the `deviceorientation` event, takes the elevation of the phone's long edge, and compares it with the calculated angle. iPhones ask for motion access first.

## Files

| File | Purpose |
|---|---|
| `index.html` | The whole app: layout, physics and drawing |
| `manifest.webmanifest` | Lets phones install it to the home screen |
| `sw.js` | Offline support |
| `icon-192.png`, `icon-512.png` | App icons |

## Safety

Throw only when nobody is near the target or in front of you.
