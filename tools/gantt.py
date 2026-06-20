#!/bin/python3

import os
import sys
import argparse
import yaml

from typing import Any
import plotly.figure_factory as ff
import plotly.io._renderers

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

    def __init__(self: Task, job_name: str, machine_name: str, stage_index: int, start: float, finish: float, s: float, p: float) -> None:
        self.job_name = job_name
        self.machine_name = machine_name
        self.stage_index = stage_index
        self.start = start
        self.finish = finish
        self.setup_time = s
        self.processing_time = p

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

    def __init__(self: ProductionLine) -> None:
        self.stages = {}

    def from_yaml(self: ProductionLine, data: dict[str, Any]) -> ProductionLine:
        stages: list[Stage] = []

        # Parse environment
        for stage_data in data["environment"]:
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
                        start=float(task_data["start"]),
                        finish=float(task_data["finish"]),
                        s=float(task_data["s"]),
                        p=float(task_data["p"])
                    )
                )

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
    if not os.path.exists(path):
        raise FileNotFoundError(f"file {path} does not exist")
    (_, ext) = os.path.splitext(path)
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
    


def generate_grantt(prod_line: ProductionLine) -> None:
    schedule = []
    for stage_name, stage in prod_line.stages.items():
        for task in stage.tasks:
            # setup body
            schedule.append(dict(
                Machine = f"[{stage_name}]: {task.machine_name}", 
                Start = task.start,
                Finish = task.start + task.setup_time,
                Job = task.job_name + " setup"
            ))
            # processing body
            schedule.append(dict(
                Machine = f"[{stage_name}]: {task.machine_name}", 
                Start = task.start + task.setup_time,
                Finish = task.finish,
                Job = task.job_name
            ))

    fig = ff.create_gantt(schedule, index_col='Job', group_tasks=True)
    fig.show("SvgRenderer")


def parse_args(args: list[str]) -> str:
    parser = argparse.ArgumentParser(
        prog="Gantt Chart Generator",
        description="Generates gantt chart of a flexible flow shop schedule generated with schedulib"
    )

    parser.add_argument("filename", type=str, help=f"currently supported: {supported_ext}")

    parsed_args = parser.parse_args(args)
    return parsed_args.filename


def main():
    args: list[str] = sys.argv
    filename: str = parse_args(args)