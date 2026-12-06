#!/usr/bin/env python3
"""Runs servo_sim for every lab scenario, saves position/velocity plots, prints metrics.

Usage: ros2 run lab3_servo_controller plot_servo.py [output_dir]
"""

import csv
import io
import os
import subprocess
import sys

import matplotlib

matplotlib.use('Agg')
import matplotlib.pyplot as plt  # noqa: E402
from ament_index_python.packages import get_package_prefix  # noqa: E402

TARGET = 0.05
DELAYS = {'actuation_delay': 0.1, 'feedback_delay': 0.05}
LOOP_DELAY = 0.15

# figure name -> list of (label, servo_sim arguments)
SCENARIOS = {
    '1_no_delay': [
        ('dt_loop = 0', {}),
    ],
    '2_with_delay': [
        ('dt_loop = 0', {}),
        ('dt_act = 100 ms, dt_fb = 50 ms', DELAYS),
    ],
    '3_compensation': [
        ('delayed P', DELAYS),
        ('delayed P + predictor', {**DELAYS, 'compensation': LOOP_DELAY}),
    ],
    '4_kp_sweep': [
        (f'Kp = {kp}', {**DELAYS, 'kp': kp}) for kp in (1.0, 2.5, 5.0, 10.0)
    ],
    '5_period_sweep': [
        (f'T = {period * 1000:.0f} ms', {**DELAYS, 'period': period})
        for period in (0.01, 0.05, 0.1, 0.2)
    ],
    '6_loop_delay_sweep': [
        (
            f'dt_loop = {loop * 1000:.0f} ms',
            {'actuation_delay': loop * 2 / 3, 'feedback_delay': loop / 3},
        )
        for loop in (0.0, 0.075, 0.15, 0.3)
    ],
    '7_wrong_delay_estimate': [
        (
            f'predictor assumes {assumed * 1000:.0f} ms (real 150 ms)',
            {**DELAYS, 'compensation': assumed},
        )
        for assumed in (0.0, 0.075, 0.15, 0.3, 0.6)
    ],
}


def find_simulator():
    prefix = get_package_prefix('lab3_servo_controller')
    return os.path.join(prefix, 'lib', 'lab3_servo_controller', 'servo_sim')


def simulate(simulator, arguments):
    command = [simulator]
    for name, value in arguments.items():
        command += [f'--{name}', str(value)]

    output = subprocess.run(command, check=True, capture_output=True, text=True).stdout
    rows = list(csv.DictReader(io.StringIO(output)))
    return {key: [float(row[key]) for row in rows] for key in rows[0]}


def describe(run, settle_window=3.0):
    """Overshoot and the size of the oscillation that is still there at the end."""
    overshoot = (max(run['position']) - TARGET) / TARGET * 100
    tail_start = run['time'][-1] - settle_window
    tail = [x for t, x in zip(run['time'], run['position']) if t >= tail_start]
    return max(overshoot, 0.0), (max(tail) - min(tail)) * 1000


def plot_figure(name, runs, output_dir):
    figure, (position_axis, velocity_axis) = plt.subplots(2, 1, sharex=True, figsize=(10, 7))

    for label, run in runs:
        position_axis.plot(run['time'], run['position'], label=label)
        velocity_axis.plot(run['time'], run['velocity'], label=label)

    position_axis.axhline(TARGET, color='gray', linestyle='--', linewidth=0.8, label='target')
    position_axis.set_ylabel('position, rad')
    position_axis.legend(fontsize=8)
    position_axis.grid(True)
    position_axis.set_title(name.replace('_', ' '))

    velocity_axis.set_ylabel('velocity, rad/s')
    velocity_axis.set_xlabel('time, s')
    velocity_axis.grid(True)

    figure.tight_layout()
    path = os.path.join(output_dir, f'{name}.png')
    figure.savefig(path, dpi=120)
    plt.close(figure)
    return path


def main():
    output_dir = sys.argv[1] if len(sys.argv) > 1 else 'servo_plots'
    os.makedirs(output_dir, exist_ok=True)
    simulator = find_simulator()

    print(f'{"scenario":<24} {"run":<44} {"overshoot":>10} {"residual p-p":>13}')
    for name, scenario in SCENARIOS.items():
        runs = [(label, simulate(simulator, arguments)) for label, arguments in scenario]

        for label, run in runs:
            overshoot, residual = describe(run)
            print(f'{name:<24} {label:<44} {overshoot:>9.1f}% {residual:>9.2f} mrad')

        print(f'  -> {plot_figure(name, runs, output_dir)}')


if __name__ == '__main__':
    main()
