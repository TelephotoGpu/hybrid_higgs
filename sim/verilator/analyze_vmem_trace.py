#!/usr/bin/env python3

import argparse
import csv
from collections import Counter, defaultdict
from pathlib import Path


PHASES = {
    256: [
        "input_layout",
        "stage_0",
        "stage_1",
        "stage_2",
        "stage_2_to_3_layout",
        "stage_3",
        "output_layout",
        "post_transform",
    ],
    1024: [
        "input_layout",
        "reorder",
        "stage_0",
        "stage_1",
        "stage_2",
        "stage_3",
        "stage_4",
        "output_layout",
        "post_transform",
    ],
    512: [
        "input_copy",
        "radix_2",
        "direct_stage_0",
        "stage_1",
        "stage_2",
        "stage_2_to_3_layout",
        "stage_3",
        "odd_output_shift",
        "final_layout",
        "post_transform",
    ],
}

FFT512_MARKERS = {
    "0xf5121000": "input_copy",
    "0xf5121001": "radix_2",
    "0xf5121002": "direct_stage_0",
    "0xf5121003": "radix_4_wrapper_setup",
    "0xf5121007": "stage_1",
    "0xf5121008": "stage_2",
    "0xf5121009": "stage_2_to_3_layout",
    "0xf512100a": "stage_3",
    "0xf5121004": "odd_output_shift",
    "0xf5121005": "final_layout",
    "0xf5121020": "stage_2_even_input_skew",
    "0xf5121021": "stage_2_odd_input_skew",
    "0xf5121022": "stage_2_even_branch",
    "0xf5121023": "stage_2_odd_branch",
    "0xf5121030": "stage_3_even_branch",
    "0xf5121031": "stage_3_odd_branch",
}


def parse_args():
    parser = argparse.ArgumentParser(
        description="Summarize transform-scoped VMEM access traces"
    )
    parser.add_argument("--trace", required=True, type=Path)
    parser.add_argument("--summary", required=True, type=Path)
    parser.add_argument("--fft-length", required=True, type=int, choices=PHASES)
    parser.add_argument("--output", required=True, type=Path)
    return parser.parse_args()


def read_active_cycles(path):
    with path.open(newline="") as source:
        rows = list(csv.DictReader(source))
    if len(rows) != 16:
        raise RuntimeError(f"expected 16 VMEM slice summaries, found {len(rows)}")
    active_cycles = {int(row["active_cycles"]) for row in rows}
    if len(active_cycles) != 1:
        raise RuntimeError("VMEM slices report different active cycle counts")
    return active_cycles.pop(), rows


def phase_names(markers, fft_length):
    if fft_length == 512:
        return {
            marker: FFT512_MARKERS.get(marker, "unknown")
            for marker in markers
        }
    phases = PHASES[fft_length]
    return {marker: phases[index] if index < len(phases) else "unknown"
            for index, marker in enumerate(markers)}


def main():
    args = parse_args()
    active_cycles, slice_rows = read_active_cycles(args.summary)
    vector_events = {}
    marker_order = []
    marker_seen = set()
    marker_cycles = defaultdict(list)
    marker_ops = Counter()
    marker_slices = defaultdict(Counter)

    with args.trace.open(newline="") as source:
        for row in csv.DictReader(source):
            marker = row["marker"]
            if marker not in marker_seen:
                marker_seen.add(marker)
                marker_order.append(marker)
            if row["port"] != "vector":
                continue
            cycle = int(row["cycle"])
            operation = row["operation"]
            slice_index = int(row["slice"])
            vector_events[(cycle, operation)] = marker
            marker_cycles[marker].append(cycle)
            marker_ops[(marker, operation)] += 1
            marker_slices[marker][slice_index] += 1

    ordered_events = sorted(vector_events)
    read_cycles = sum(operation == "read" for _, operation in ordered_events)
    write_cycles = sum(operation == "write" for _, operation in ordered_events)
    access_cycles = len(ordered_events)
    event_cycles = sorted({cycle for cycle, _ in ordered_events})
    idle_gaps = [
        max(0, (right - left) // 2 - 1)
        for left, right in zip(event_cycles, event_cycles[1:])
    ]
    longest_idle_gap = max(idle_gaps, default=0)
    utilization = access_cycles / active_cycles if active_cycles else 0.0

    vector_stalls = sum(int(row["vector_stalls"]) for row in slice_rows)
    same_address_hazards = sum(
        int(row["same_address_hazards"]) for row in slice_rows
    )
    write_write_hazards = sum(
        int(row["write_write_hazards"]) for row in slice_rows
    )

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="") as destination:
        fields = [
            "schema",
            "fft_length",
            "scope",
            "marker",
            "active_cycles",
            "read_cycles",
            "write_cycles",
            "access_cycles",
            "accesses_per_sample",
            "issue_utilization",
            "longest_idle_gap",
            "vector_stalls",
            "same_address_hazards",
            "write_write_hazards",
            "min_slice_accesses",
            "max_slice_accesses",
        ]
        writer = csv.DictWriter(destination, fieldnames=fields)
        writer.writeheader()
        writer.writerow({
            "schema": "higgs-vmem-analysis-v1",
            "fft_length": args.fft_length,
            "scope": "transform",
            "marker": "",
            "active_cycles": active_cycles,
            "read_cycles": read_cycles,
            "write_cycles": write_cycles,
            "access_cycles": access_cycles,
            "accesses_per_sample": f"{access_cycles / args.fft_length:.6f}",
            "issue_utilization": f"{utilization:.6f}",
            "longest_idle_gap": longest_idle_gap,
            "vector_stalls": vector_stalls,
            "same_address_hazards": same_address_hazards,
            "write_write_hazards": write_write_hazards,
            "min_slice_accesses": min(
                int(row["vector_reads"]) + int(row["vector_writes"])
                for row in slice_rows
            ),
            "max_slice_accesses": max(
                int(row["vector_reads"]) + int(row["vector_writes"])
                for row in slice_rows
            ),
        })

        names = phase_names(marker_order, args.fft_length)
        for marker in marker_order:
            cycles = marker_cycles[marker]
            if not cycles:
                continue
            unique_cycles = sorted(set(cycles))
            span_cycles = (unique_cycles[-1] - unique_cycles[0]) // 2 + 1
            phase_idle_gaps = [
                max(0, (right - left) // 2 - 1)
                for left, right in zip(unique_cycles, unique_cycles[1:])
            ]
            phase_access_cycles = len({
                (cycle, operation)
                for cycle, operation in ordered_events
                if vector_events[(cycle, operation)] == marker
            })
            slice_accesses = marker_slices[marker]
            writer.writerow({
                "schema": "higgs-vmem-analysis-v1",
                "fft_length": args.fft_length,
                "scope": names[marker],
                "marker": marker,
                "active_cycles": span_cycles,
                "read_cycles": marker_ops[(marker, "read")] // 16,
                "write_cycles": marker_ops[(marker, "write")] // 16,
                "access_cycles": phase_access_cycles,
                "accesses_per_sample": "",
                "issue_utilization": f"{phase_access_cycles / span_cycles:.6f}",
                "longest_idle_gap": max(phase_idle_gaps, default=0),
                "vector_stalls": "",
                "same_address_hazards": "",
                "write_write_hazards": "",
                "min_slice_accesses": min(slice_accesses.values()),
                "max_slice_accesses": max(slice_accesses.values()),
            })

    print(
        f"FFT{args.fft_length}: {access_cycles} vector access cycles "
        f"({read_cycles} read, {write_cycles} write) in {active_cycles} cycles; "
        f"issue utilization {utilization:.1%}, longest idle gap "
        f"{longest_idle_gap} cycles, stalls {vector_stalls}, "
        f"hazards {same_address_hazards}"
    )


if __name__ == "__main__":
    main()
