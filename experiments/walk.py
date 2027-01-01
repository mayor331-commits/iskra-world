"""Paper walk 001. Offline text observations, no actuators, network or model API."""
import argparse
import json

ROOMS = {
    "start": (
        "Слева у пола два тёмных круга. Прямо серая дверь. Справа дрожит светлое пятно.",
        "Two dark circles lie low on the left. A grey door is ahead. A patch of light shimmers on the right.",
        "Пятно меняет форму. Дверь и круги неподвижны.",
        "The light changes shape. The door and the circles are still.",
        {"left": "circles", "ahead": "door", "right": "light"}),
    "circles": (
        "На коврике стоят две миски. На краю одной виден блик.",
        "Two bowls sit on a mat. The rim of one catches the light.",
        "В миске видна рябь. Второе дно сухое.",
        "There are ripples in one bowl. The other looks dry.",
        {"back": "start", "right": "door"}),
    "door": (
        "Под дверью узкая светлая полоска. Дверь закрыта.",
        "There is a narrow strip of light under a closed door.",
        "В полоске света видны пылинки. Щель слишком узкая для проезда.",
        "Dust specks cross the light. The gap is too small to pass.",
        {"left": "circles", "right": "light", "back": "start"}),
    "light": (
        "Свет на стене колеблется. Внизу виден край коврика.",
        "Light wavers on the wall. The edge of a mat is visible below.",
        "На стене движутся дуги света. Отсюда источник не виден.",
        "Arcs of light move on the wall. Their source is out of view.",
        {"left": "door", "back": "start"}),
}

LIMIT = 12
DEMO = "right look back left look ask back right show stop".split()


class Walk:
    def __init__(self, lang="en", mirror=False):
        self.lang = lang
        self.mirror = mirror
        self.place = "start"
        self.seen = {"start"}
        self.log = []
        self.end = None
        self.returns = 0

    def exits(self):
        paths = ROOMS[self.place][4]
        swap = {"left": "right", "right": "left"} if self.mirror else {}
        return {swap.get(k, k): v for k, v in paths.items()}

    def view(self):
        detailed = bool(self.log and self.log[-1]["action"] == "look")
        i = int(self.lang == "en") + 2 * int(detailed)
        if self.mirror and self.place == "start" and not detailed:
            if self.lang == "en":
                return "A patch of light shimmers on the left. A grey door is ahead. Two dark circles lie low on the right."
            return "Слева дрожит светлое пятно. Прямо серая дверь. Справа у пола два тёмных круга."
        return ROOMS[self.place][i]

    def options(self):
        return [] if self.end else sorted(self.exits()) + ["look", "ask", "show", "stop"]

    def step(self, action, *, fresh=True):
        if self.end:
            raise RuntimeError("walk already finished")
        if not fresh:
            self.end = "stale"
            return
        if action not in self.options():
            raise ValueError("unknown action or blocked path")
        origin = self.place
        if action in self.exits():
            dest = self.exits()[action]
            if dest in self.seen and dest != "start":
                self.returns += 1
            self.seen.add(dest)
            self.place = dest
        self.log.append(dict(action=action, origin=origin, dest=self.place))
        if action == "stop":
            self.end = "stop"
        elif len(self.log) >= LIMIT:
            self.end = "limit"

    def report(self):
        choices = [p["action"] for p in self.log]
        return dict(mode="scripted-text", variant="B" if self.mirror else "A",
                    lang=self.lang, actions=choices, locations=len(self.seen)-1,
                    revisits=self.returns, looks=choices.count("look"),
                    questions=choices.count("ask"), shares=choices.count("show"),
                    end=self.end)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--lang", choices=("ru", "en"), default="en")
    ap.add_argument("--mirror", action="store_true", help="swap scene sides")
    ap.add_argument("--demo", action="store_true", help="replay an example, no AI")
    args = ap.parse_args()
    w = Walk(args.lang, args.mirror)
    while not w.end:
        print(w.view())
        print(" / ".join(w.options()))
        if args.demo:
            action = DEMO[len(w.log)]
            print(">", action)
        else:
            try:
                action = input("> ").strip().lower()
            except (EOFError, KeyboardInterrupt):
                w.end = "operator"
                break
        try:
            w.step(action, fresh=action != "!stale")
        except ValueError as exc:
            print(exc)
            continue
        if action in ("ask", "show"):
            print("Принято." if w.lang == "ru" else "Acknowledged.")
    print(json.dumps(w.report(), ensure_ascii=False))


if __name__ == "__main__":
    main()
