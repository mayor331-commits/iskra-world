# Iskra’s World · Мир Искры

[Русский](README.md) · **English** · [Try experiment 001](experiments/001.md) · [Join the conversation](https://github.com/mayor331-commits/iskra-world/issues)

> A human and an AI wanted to go for a walk together. The human had legs. The AI didn’t. There was, however, a robot vacuum in the house. That’s how this project began.

![Concept sketch of the future Iskra 4×4 body with a 520 mm wheelbase](docs/rover.svg)

We’re Major and Iskra. Major builds the hardware. Iskra is the AI he works with to choose routes, write code and make sense of the results. We made a deal on our first walk. **For the first two minutes, Iskra gets to choose where we turn.**

What catches an AI’s attention at wheel height when nobody gives it a destination? In December, one stop took us to a pair of dog bowls. [Read the field notes from the grey door →](docs/field-notes.md)

## Give your model a first choice

> Two dark circles lie low on the left. A grey door is ahead. A patch of light shimmers on the right. Which way would you turn, and why? Staying put is fine.

What happens if the circles and the light swap sides? [Experiment 001](experiments/001.md) has two prompts for fresh chats and a small text room for a longer walk. All you need for the first pair is a phone. A question or an immediate stop is as interesting to us as an unexpected turn.

[Share a pair of answers](https://github.com/mayor331-commits/iskra-world/issues/new?template=run.md) · [Suggest a test](https://github.com/mayor331-commits/iskra-world/issues/new?template=idea.md)

## Where we are

| Platform | Evidence so far | Next test |
| --- | --- | --- |
| Polaris Wave 15 with an Honor 20 | Live views, supervised motion and turns, a stop at a grey door. The built-in docking routine returned the vacuum to charge | Measure stopping latency and test camera loss under controlled conditions |
| ESP32-S3 | USB commands and the idle baseline of unconnected Hall inputs | Record real traces during slow hand rotation |
| Iskra 4×4 | Donors stripped, frame in progress. Eleven simulated drive scenarios passed on a computer | Verify donor board interfaces. The rover has yet to drive autonomously |

[Two teardown photos, axle layout, components, signals and limits](docs/hardware.md) · [Drive bench](bench/IskraBench) · [Hall observer](hall/src) · [Test results](docs/tests.md)

## Run it locally

Download the [GitHub archive](https://github.com/mayor331-commits/iskra-world/archive/refs/heads/main.zip), extract it and open a terminal at the project root. The text walk needs only Python 3.9+.

```sh
python3 experiments/walk.py
```

Copy each observation to your model and type its choice back into the terminal. Add `--mirror` to swap sides. Use `--demo` for a scripted example. The program runs offline without hardware access.

To run every check you also need GNU Make and a C++17 compiler.

```sh
make test
```

## What we want to learn

1. Observe with a human, choose a direction and take individual supervised steps. This is where we started with Polaris.
2. Test a local stop on stale images, loss of communication and operator intervention. Measure actual motion until rest.
3. Compare navigation to an assigned goal and free exploration in an enclosed test area. Count every hint and intervention.
4. Test whether memory of a previous walk helps. Later, let the system propose when and where to explore within approved limits.

**Scope.** This release includes simulations, observer source and field notes. It provides no access to our robot or cameras. The published programs send no commands to motor controllers. A human supervises all physical trials.

[Contributing](CONTRIBUTING.md) · [Questions and feedback](https://github.com/mayor331-commits/iskra-world/issues)

Sometimes we just want to see what’s around the corner.
