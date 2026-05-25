# NS-3 CSMA/CA WiFi Ad-hoc Labwork

This repository contains an academic labwork project for the **Network Simulation** course.  
The project evaluates the performance of the **CSMA/CA protocol** in WiFi ad-hoc networks using **NS-3.39**.

> This is a coursework/labwork repository. It is intended for academic reference, result verification, and report submission support.

---

## Labwork Requirement

The original labwork requires evaluating the performance of the CSMA/CA protocol in WiFi ad-hoc mode:

> Consider CSMA/CA protocol in WiFi networks working in ad-hoc mode.  
> Evaluate the performance of the protocol without RTS/CTS scheme when the number of nodes within a communication range increases from 2 to 30.

The required workflow includes:

1. Design
2. Implementing
3. Data Collection and Report

---

## Project Overview

The simulation evaluates how network performance changes when the number of WiFi ad-hoc nodes increases from **2 to 30**.

The main performance metrics are:

| Metric | Description |
|---|---|
| Throughput | Amount of successfully received data per second |
| Average Delay | Average time taken for packets to reach the receiver |
| Packet Loss | Percentage of transmitted packets that are not successfully received |
| PDR | Packet Delivery Ratio, percentage of packets successfully delivered |

---

## Simulation Scenario

| Parameter | Value |
|---|---|
| Simulator | NS-3.39 |
| Network type | WiFi ad-hoc |
| MAC protocol | CSMA/CA |
| RTS/CTS | Disabled |
| WiFi standard | 802.11b |
| Data rate | DsssRate11Mbps |
| Number of nodes | 2 to 30 |
| Receiver | Node 0 |
| Senders | All remaining nodes |
| Traffic type | UDP |
| Packet size | 1024 bytes |
| Application rate | 1 Mbps per sender |
| Simulation time | 10 seconds |
| Measurement time | 9 seconds |

---

## Repository Structure

```text
.
├── src/
│   └── csma-ca-simulation.cc
│
├── scripts/
│   └── generate_csma_ca_charts.py
│
├── results/
│   ├── csma-ca-summary.csv
│   ├── throughput_vs_nodes.png
│   ├── avg_delay_vs_nodes.png
│   ├── packet_loss_vs_nodes.png
│   └── pdr_vs_nodes.png
│
├── docs/
│   └── MPM_Labwork5_Final_Report.pdf
│
├── README.md
└── .gitignore
```

---

## How to Run the Simulation

The NS-3 simulation should be run inside the NS-3.39 project directory.

```bash
cd /mnt/d/Project/USTH_Project/ns-3/ns-allinone-3.39/ns-3.39
```

Build the project:

```bash
cmake --build build -j$(nproc)
```

Run the full simulation from 2 to 30 nodes:

```bash
./build/scratch/ns3.39-csma-ca-simulation-default --runAll=1 --minNodes=2 --maxNodes=30 --stepNodes=2
```

The simulation generates the main summary file:

```text
csma-ca-summary.csv
```

It also generates per-flow CSV files for each node scenario.

---

## How to Generate Charts

The charts are generated from the CSV result file using Python.

```bash
python3 generate_csma_ca_charts.py
```

The Python script reads:

```text
csma-ca-summary.csv
```

and generates:

```text
throughput_vs_nodes.png
avg_delay_vs_nodes.png
packet_loss_vs_nodes.png
pdr_vs_nodes.png
```

Required Python libraries:

```bash
pip install pandas matplotlib
```

---

## Results Preview

### Throughput and Average Delay

| Throughput vs Number of Nodes | Average Delay vs Number of Nodes |
|---|---|
| <img src="results/throughput_vs_nodes.png" width="420"> | <img src="results/avg_delay_vs_nodes.png" width="420"> |

### Packet Loss and PDR

| Packet Loss vs Number of Nodes | PDR vs Number of Nodes |
|---|---|
| <img src="results/packet_loss_vs_nodes.png" width="420"> | <img src="results/pdr_vs_nodes.png" width="420"> |

---

## Key Observations

From the simulation results:

- From **2 to 6 nodes**, the network performs well.
  - Packet loss is approximately 0%.
  - PDR remains close to 100%.
  - Average delay is very low.

- From **8 nodes onward**, performance degradation becomes clear.
  - Packet loss increases significantly.
  - PDR decreases.
  - Average delay increases sharply.

- Throughput increases at the beginning but becomes saturated around **5.5–5.8 Mbps**.

These results show that CSMA/CA without RTS/CTS works effectively when the number of nodes is small, but its performance becomes limited in denser WiFi ad-hoc networks due to channel contention, backoff, collision, and congestion.

---

## Report

The final report is available in the `docs/` folder:

```text
docs/MPM_Labwork5_Final_Report.pdf
```

The report includes:

- Background theory
- Simulation design
- Implementation details
- Performance metric formulas
- Result charts
- Result analysis
- Conclusion

---

## Notes

This repository is intended as an academic labwork archive.  
It is not a production-level network simulation framework.
