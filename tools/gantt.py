#!/usr/bin/env python3

import os
import argparse
import colorsys
import yaml

from copy import deepcopy
from typing import Any
import plotly.graph_objects as go

class InvalidFileExtension(Exception):
    pass

class UnsupportedError(Exception):
    pass


# TODO: add support for ".toml", add ".json"
supported_ext: list[str] = [".yaml", ".yml"] 

class Task:
    job_name: str
    stage_index: int
    machine_name: str
    start: float
    finish: float
    setup_time: float
    processing_time: float
    critical: bool
    slack: float

    def __init__(self: Task, job_name: str, machine_name: str, stage_index: int, start: float, finish: float, s: float, p: float, critical: bool, slack: float) -> None:
        self.job_name = job_name
        self.machine_name = machine_name
        self.stage_index = stage_index
        self.start = start
        self.finish = finish
        self.setup_time = s
        self.processing_time = p
        self.critical = critical
        self.slack = slack

class Job:
    name: str
    index: int
    release_date: float
    due_date: float
    weight: float

    def __init__(self: Job, name: str, index: int, r: float, d: float, w: float) -> None:
        self.name = name
        self.index = index
        self.release_date = r
        self.due_date = d
        self.weight = w

class Machine:
    name: str
    index: int
    speed: float

    def __init__(self: Machine, name: str, index: int, speed: float) -> None:
        self.name = name
        self.index = index
        self.speed = speed

class Stage:
    name: str
    index: int
    machines: dict[str, Machine]
    tasks: list[Task]

    def __init__(self: Stage, name: str, index: int, machines: list[Machine]) -> None:
        self.name = name
        self.index = index
        self.machines = {}
        for m in machines:
            self.machines[m.name] = m
        self.tasks = []

    def push_task(self: Stage, task: Task) -> None:
        self.tasks.append(task)


class ProductionLine:
    stages: dict[str, Stage]
    jobs: dict[str, Job]
    stage_count: int
    job_count: int

    def __init__(self: ProductionLine) -> None:
        self.stages = {}
        self.jobs = {}
        self.stage_count = 0
        self.job_count = 0

    def from_yaml(self: ProductionLine, data: dict[str, Any]) -> ProductionLine:
        stages: list[Stage] = []
        jobs: list[Job] = []

        # Parse environment
        ffsenv = data["environment"]
        self.job_count = ffsenv["job-count"]
        self.stage_count = ffsenv["stage-count"]
        for stage_data in ffsenv["stages"]:
            machines: list[Machine] = []

            for machine_data in stage_data["machines"]:
                machines.append(
                    Machine(
                        name=str(machine_data["name"]),
                        index=int(machine_data["index"]),
                        speed=float(machine_data["v"])
                    )
                )

            stages.append(
                Stage(
                    name=str(stage_data["name"]),
                    index=int(stage_data["index"]),
                    machines=machines
                )
            )

        for s in stages:
            self.stages[s.name] = s

        
        for job_data in ffsenv["jobs"]:
            jobs.append(Job(
                name=str(job_data["name"]),
                index=int(job_data["index"]),
                r=float(job_data["release"]),
                d=float(job_data["due"]),
                w=float(job_data["weight"])
            ))

        for j in jobs:
            self.jobs[j.name] = j

        # Parse schedule
        for schedule_stage in data["schedule"]:
            stage_name: str = str(schedule_stage["stage"])

            if stage_name not in self.stages:
                raise ValueError(f"Unknown stage '{stage_name}'")

            stage: Stage = self.stages[stage_name]

            for task_data in schedule_stage["tasks"]:
                stage.tasks.append(
                    Task(
                        job_name=str(task_data["name"]),
                        machine_name=str(task_data["machine"]),
                        stage_index=stage.index,
                        start=float(task_data["setup-start"]),
                        finish=float(task_data["finish"]),
                        s=float(task_data["s"]),
                        p=float(task_data["p"]),
                        critical=bool(task_data["critical"]),
                        slack=task_data["slack"]
                    )
                )

        if len(self.stages) != self.stage_count:
            print(f"Error: invalid stage count - expected={self.stage_count}, got={len(self.stages)}")
        if len(self.jobs) != self.job_count:
            print(f"Error: invalid stage count - expected={self.job_count}, got={len(self.jobs)}")

        return self


def parse_yaml(path: str) -> ProductionLine:
    if not os.path.exists(path):
        raise FileNotFoundError(f"file {path} does not exist")
    if not path.endswith(".yml") and not path.endswith(".yaml"):
        raise InvalidFileExtension(f"Invalid yaml extension for file '{path}'")
    production_line: ProductionLine = ProductionLine()
    with open(path, 'r') as stream:
        data = yaml.safe_load(stream)
        production_line.from_yaml(data)
    return production_line

def parse_toml(path: str) -> ProductionLine:
    raise UnsupportedError("parsing .toml files is currently not supported")

def parse_json(path: str) -> ProductionLine:
    raise UnsupportedError("parsing .json files is currently not supported")

def parse(path: str) -> ProductionLine:
    (_, ext) = os.path.splitext(path)
    # throws FileNotFoundError, InvalidFileExtension
    if ext == ".yaml":
        return parse_yaml(path)
    elif ext == ".yml":
        return parse_yaml(path)
    elif ext == ".toml":
        return parse_toml(path)
    elif ext == ".json":
        return parse_json(path)
    else:
        raise UnsupportedError(f"parsing '{ext}' files is currently not supported")
    

# Source - https://stackoverflow.com/a/49601444
# Posted by Ian Hincks, modified by community. See post 'Timeline' for change history
# Retrieved 2026-06-21, License - CC BY-SA 4.0
def lighten_color(color, amount=0.5) -> tuple[float, float, float]:
    # Lightens the given color by multiplying (1-luminosity) by the given amount.
    # Input can be matplotlib color string, hex string, or RGB tuple.
    import matplotlib.colors as mc
    import colorsys
    try:
        c = mc.cnames[color]
    except:
        c = color
    c = colorsys.rgb_to_hls(*mc.to_rgb(c))
    return colorsys.hls_to_rgb(c[0], 1 - amount * (1 - c[1]), c[2])

def to_rgb256(color: tuple[float, float, float]):
    r: int = int(color[0] * 255)
    g: int = int(color[1] * 255)
    b: int = int(color[2] * 255)
    return (r, g, b)

def rgb_to_plotly(rgb):
    r, g, b = rgb
    return f"rgb({r},{g},{b})"


def generate_colors(names: list[str], saturation: float = 0.65, value: float = 0.9) -> dict[str, tuple[float, float, float]]:
    golden_ratio = 0.618033988749895
    colors: dict[str, tuple[float, float, float]] = {}
    hue = 0.0

    for name in names:
        hue = (hue + golden_ratio) % 1.0
        rgb = colorsys.hsv_to_rgb(
            hue,
            saturation,
            value
        )
        colors[name] = rgb

    return colors


def generate_gantt(prod_line: ProductionLine, img_path: str) -> None:
    schedule = []
    colors: dict[str, tuple[float, float, float]] = generate_colors(list(prod_line.jobs.keys()))


    for stage_name, stage in prod_line.stages.items():
        for task in stage.tasks:
            job: Job = prod_line.jobs[task.job_name]

            color = colors[task.job_name]
            setup_color = lighten_color(color=color, amount=1.5) # darkens
            color_str = rgb_to_plotly(to_rgb256(color))
            setup_color_str = rgb_to_plotly(to_rgb256(setup_color))

            # setup body
            schedule.append(dict(
                machine = f"[{stage_name}]: {task.machine_name}",
                start = task.start,
                finish = task.start + task.setup_time,
                job = task.job_name + " setup",
                color = setup_color_str,
                label = "",
                text = f"job '{job.name}' setup: s={task.setup_time} [{task.start};{task.finish}], due={job.due_date}, importance={job.weight}",
                critical = False,
                slack = task.slack
            ))
            # processing body
            schedule.append(dict(
                machine = f"[{stage_name}]: {task.machine_name}", 
                start = task.start + task.setup_time,
                finish = task.finish,
                job = task.job_name,
                color = color_str,
                label = job.name,
                text = f"job '{job.name}': p={task.processing_time} [{task.start};{task.finish}], release={job.release_date}, due={job.due_date}, importance={job.weight}",
                critical = task.critical,
                slack = task.slack
            ))

    fig = go.Figure()

    for row in reversed(schedule):
        fig.add_trace(
            go.Bar(
                x=[row["finish"] - row["start"]],
                y=[row["machine"]],
                base=[row["start"]],
                orientation="h",
                name=row["job"],
                marker_color=row["color"],
                text=row["label"],
                hovertext=row["text"],
                marker=dict(
                    color="steelblue",
                    line=dict(
                        color=["rgba(0,0,0,0)" if not row["critical"] else "red"],
                        width=[0 if not row["critical"] else 3],
                    )
                )

            )
        )

    fig.update_layout(barmode="overlay")
    if len(img_path) == 0:
        fig.show()
    else:
        try:
            fig.write_image(img_path)
        except (Exception) as ex:
            print(f"Error: Could not save plot to {img_path}. Reason: {ex}")



def parse_args() -> tuple[str, str] :
    parser = argparse.ArgumentParser(
        prog="Gantt Chart Generator",
        description="Generates gantt chart of a flexible flow shop schedule generated with schedulib"
    )

    parser.add_argument("-v", "--version", action='version', version='%(prog)s 0.1')
    parser.add_argument("filename", type=str, help=f"currently supported: {supported_ext}")
    parser.add_argument("--img", nargs='?', type=str, help=f"output into image file\nsupported extensions: .png, .svg, .jpg, .html")

    parsed_args = parser.parse_args()
    filename: str = parsed_args.filename
    img_path: str = parsed_args.img if parsed_args.img != None else ""
    return (filename, img_path)


def main():
    filename, img_path = parse_args()

    prod_line: ProductionLine
    try:
        prod_line = parse(filename)
    except (FileNotFoundError, UnsupportedError, InvalidFileExtension) as ex:
        print(f"Error: {ex}")
    finally:
        generate_gantt(prod_line, img_path)

if __name__ == "__main__":
    main()