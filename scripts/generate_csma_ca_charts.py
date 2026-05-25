"""
Generate 4 performance charts for NS-3 CSMA/CA WiFi ad-hoc simulation.

Input file:
    csma-ca-summary.csv

Output files:
    throughput_vs_nodes.png
    avg_delay_vs_nodes.png
    packet_loss_vs_nodes.png
    pdr_vs_nodes.png

How to run:
    python generate_csma_ca_charts.py

Required libraries:
    pip install pandas matplotlib
"""

from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt


def main():
    input_csv = Path("csma-ca-summary.csv")

    if not input_csv.exists():
        raise FileNotFoundError(
            "Cannot find csma-ca-summary.csv. "
            "Please put this Python file in the same folder as csma-ca-summary.csv."
        )

    df = pd.read_csv(input_csv)

    required_columns = [
        "numNodes",
        "throughputMbps",
        "avgDelayMs",
        "packetLossPercent",
        "pdrPercent",
    ]

    missing_columns = [col for col in required_columns if col not in df.columns]
    if missing_columns:
        raise ValueError(f"Missing required columns in CSV file: {missing_columns}")

    df = df.sort_values("numNodes")

    chart_specs = [
        {
            "y": "throughputMbps",
            "title": "Throughput vs Number of Nodes",
            "ylabel": "Throughput (Mbps)",
            "filename": "throughput_vs_nodes.png",
        },
        {
            "y": "avgDelayMs",
            "title": "Average Delay vs Number of Nodes",
            "ylabel": "Average Delay (ms)",
            "filename": "avg_delay_vs_nodes.png",
        },
        {
            "y": "packetLossPercent",
            "title": "Packet Loss vs Number of Nodes",
            "ylabel": "Packet Loss (%)",
            "filename": "packet_loss_vs_nodes.png",
        },
        {
            "y": "pdrPercent",
            "title": "Packet Delivery Ratio vs Number of Nodes",
            "ylabel": "PDR (%)",
            "filename": "pdr_vs_nodes.png",
        },
    ]

    for spec in chart_specs:
        fig, ax = plt.subplots(figsize=(8, 5))

        ax.plot(
            df["numNodes"],
            df[spec["y"]],
            marker="o",
            linewidth=2,
        )

        ax.set_title(spec["title"])
        ax.set_xlabel("Number of Nodes")
        ax.set_ylabel(spec["ylabel"])
        ax.set_xticks(df["numNodes"])
        ax.grid(True, linestyle="--", alpha=0.5)

        fig.tight_layout()
        fig.savefig(spec["filename"], dpi=300, bbox_inches="tight")
        plt.close(fig)

        print(f"Created: {spec['filename']}")

    print("Done. All 4 charts were generated from csma-ca-summary.csv.")


if __name__ == "__main__":
    main()
