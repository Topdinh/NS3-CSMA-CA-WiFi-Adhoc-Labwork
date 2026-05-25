/*
 * Project: CSMA/CA Wifi Ad-hoc Simulation in NS-3.39
 *
 * Mục tiêu:
 * - Mô phỏng mạng Wifi ad-hoc dùng CSMA/CA.
 * - Không dùng RTS/CTS.
 * - Thay đổi số lượng node để đo throughput, delay, packet loss.
 * - Xuất kết quả ra CSV để vẽ biểu đồ và viết báo cáo.
 *
 * Cách chạy ví dụ:
 * ./build/scratch/ns3.39-csma-ca-simulation-default --numNodes=10
 *
 * Chạy toàn bộ từ 2 đến 30 node:
 * ./build/scratch/ns3.39-csma-ca-simulation-default --runAll=1
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"

#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <cmath>
#include <map>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("CsmaCaSimulation");

/*
 * Hàm kiểm tra file CSV có cần ghi header hay không.
 *
 * Lý do cần hàm này:
 * - Trong main(), nếu overwriteSummary = true thì chương trình sẽ tạo một file CSV rỗng.
 * - Nếu chỉ kiểm tra "file có tồn tại không", chương trình sẽ tưởng file đã có header.
 * - Vì vậy cần kiểm tra thêm: file có đang rỗng hay không.
 *
 * Trả về true nếu:
 * - File chưa tồn tại, hoặc
 * - File tồn tại nhưng đang rỗng.
 */
bool
ShouldWriteHeader(const std::string& filename)
{
    std::ifstream file(filename, std::ios::ate);

    if (!file.good())
    {
        return true;
    }

    return file.tellg() == 0;
}

/*
 * Hàm chạy một kịch bản mô phỏng với số node cụ thể.
 *
 * numNodes       : số lượng node trong mạng ad-hoc
 * simTime        : tổng thời gian mô phỏng
 * appStartTime   : thời điểm bắt đầu gửi dữ liệu
 * packetSize     : kích thước gói tin UDP
 * appRate        : tốc độ gửi dữ liệu của mỗi node
 * nodeDistance   : khoảng cách giữa các node trong grid
 * summaryCsv     : file CSV tổng hợp kết quả
 * flowCsvPrefix  : prefix cho file CSV chi tiết từng flow
 * enablePcap     : bật/tắt file pcap để debug bằng Wireshark
 */
void
RunOneScenario(uint32_t numNodes,
               double simTime,
               double appStartTime,
               uint32_t packetSize,
               std::string appRate,
               double nodeDistance,
               std::string summaryCsv,
               std::string flowCsvPrefix,
               bool enablePcap)
{
    std::cout << "\n========================================\n";
    std::cout << "Running scenario with " << numNodes << " nodes\n";
    std::cout << "========================================\n";

    /*
     * Tắt RTS/CTS.
     * Đặt threshold rất cao để packet thông thường không kích hoạt RTS/CTS.
     * Đây là yêu cầu quan trọng của project: mô phỏng CSMA/CA không dùng RTS/CTS.
     */
    Config::SetDefault("ns3::WifiRemoteStationManager::RtsCtsThreshold",
                       UintegerValue(65535));

    /*
     * Tạo các node.
     * Node 0 sẽ đóng vai trò receiver.
     * Các node còn lại sẽ gửi UDP traffic về node 0.
     */
    NodeContainer nodes;
    nodes.Create(numNodes);

    /*
     * Cấu hình Wifi channel và physical layer.
     * YansWifiChannel/YansWifiPhy là mô hình PHY phổ biến trong NS-3.
     */
    YansWifiChannelHelper channel = YansWifiChannelHelper::Default();

    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());

    /*
     * Cấu hình Wifi chuẩn 802.11b.
     * Dùng ConstantRateWifiManager để giữ data rate ổn định,
     * giúp kết quả dễ giải thích hơn khi so sánh số node.
     */
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211b);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode", StringValue("DsssRate11Mbps"),
                                 "ControlMode", StringValue("DsssRate11Mbps"));

    /*
     * Cấu hình MAC layer ở chế độ Ad-hoc.
     * Ad-hoc nghĩa là các node giao tiếp trực tiếp, không có Access Point.
     */
    WifiMacHelper mac;
    mac.SetType("ns3::AdhocWifiMac");

    /*
     * Gắn Wifi NetDevice vào toàn bộ node.
     */
    NetDeviceContainer devices;
    devices = wifi.Install(phy, mac, nodes);

    /*
     * Nếu cần debug chi tiết packet bằng Wireshark, bật PCAP.
     * Bình thường để false cho nhẹ.
     */
    if (enablePcap)
    {
        phy.EnablePcapAll("csma-ca-adhoc");
    }

    /*
     * Cấu hình vị trí node.
     * Dùng ConstantPositionMobilityModel để node đứng yên.
     * Dùng GridPositionAllocator để sắp xếp node dạng lưới.
     *
     * Lý do chọn node đứng yên:
     * - Dễ kiểm soát thí nghiệm.
     * - Khi thay đổi số node, kết quả chủ yếu phản ánh ảnh hưởng của contention/congestion.
     */
    uint32_t gridWidth = static_cast<uint32_t>(std::ceil(std::sqrt(numNodes)));

    MobilityHelper mobility;
    mobility.SetPositionAllocator("ns3::GridPositionAllocator",
                                  "MinX", DoubleValue(0.0),
                                  "MinY", DoubleValue(0.0),
                                  "DeltaX", DoubleValue(nodeDistance),
                                  "DeltaY", DoubleValue(nodeDistance),
                                  "GridWidth", UintegerValue(gridWidth),
                                  "LayoutType", StringValue("RowFirst"));

    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(nodes);

    /*
     * Cài Internet stack để các node có IP và có thể gửi UDP.
     */
    InternetStackHelper internet;
    internet.Install(nodes);

    /*
     * Gán địa chỉ IPv4 cho các node.
     */
    Ipv4AddressHelper ipv4;
    ipv4.SetBase("10.0.0.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces = ipv4.Assign(devices);

    /*
     * Cài UDP PacketSink trên node 0.
     * Node 0 là receiver nhận dữ liệu từ các node còn lại.
     */
    uint16_t port = 5000;

    PacketSinkHelper sinkHelper("ns3::UdpSocketFactory",
                                InetSocketAddress(Ipv4Address::GetAny(), port));

    ApplicationContainer sinkApp = sinkHelper.Install(nodes.Get(0));
    sinkApp.Start(Seconds(0.0));
    sinkApp.Stop(Seconds(simTime));

    /*
     * Cài UDP OnOffApplication trên các node gửi.
     * Mỗi node từ 1 đến numNodes-1 sẽ gửi traffic về node 0.
     *
     * Khi numNodes tăng:
     * - Nhiều node cùng tranh chấp kênh truyền hơn.
     * - CSMA/CA phải backoff nhiều hơn.
     * - Delay và packet loss có thể tăng.
     * - Throughput có thể tăng đến một mức rồi bão hòa hoặc giảm.
     */
    for (uint32_t i = 1; i < numNodes; ++i)
    {
        OnOffHelper onoff("ns3::UdpSocketFactory",
                          InetSocketAddress(interfaces.GetAddress(0), port));

        onoff.SetAttribute("DataRate", DataRateValue(DataRate(appRate)));
        onoff.SetAttribute("PacketSize", UintegerValue(packetSize));

        /*
         * OnTime = 1, OffTime = 0 nghĩa là gửi liên tục theo appRate.
         * Đây là traffic CBR gần đúng.
         */
        onoff.SetAttribute("OnTime",
                           StringValue("ns3::ConstantRandomVariable[Constant=1]"));
        onoff.SetAttribute("OffTime",
                           StringValue("ns3::ConstantRandomVariable[Constant=0]"));

        ApplicationContainer senderApp = onoff.Install(nodes.Get(i));

        /*
         * Cho các node gửi lệch nhau một chút để tránh tất cả bắt đầu đúng cùng một thời điểm.
         */
        senderApp.Start(Seconds(appStartTime + i * 0.01));
        senderApp.Stop(Seconds(simTime));
    }

    /*
     * FlowMonitor dùng để đo:
     * - txPackets
     * - rxPackets
     * - lostPackets
     * - delay
     * - throughput
     */
    FlowMonitorHelper flowHelper;
    Ptr<FlowMonitor> monitor = flowHelper.InstallAll();

    /*
     * Chạy mô phỏng.
     */
    Simulator::Stop(Seconds(simTime));
    Simulator::Run();

    /*
     * Sau khi mô phỏng xong, lấy thống kê FlowMonitor.
     */
    monitor->CheckForLostPackets();

    Ptr<Ipv4FlowClassifier> classifier =
        DynamicCast<Ipv4FlowClassifier>(flowHelper.GetClassifier());

    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();

    uint64_t totalTxPackets = 0;
    uint64_t totalRxPackets = 0;
    uint64_t totalLostPackets = 0;
    uint64_t totalRxBytes = 0;
    double totalDelaySeconds = 0.0;

    /*
     * Tạo file CSV chi tiết từng flow.
     * Ví dụ: csma-ca-flows_nodes_10.csv
     */
    std::ostringstream flowFilename;
    flowFilename << flowCsvPrefix << "_nodes_" << numNodes << ".csv";

    std::ofstream flowCsv(flowFilename.str());
    flowCsv << "flowId,source,destination,txPackets,rxPackets,lostPackets,"
            << "throughputMbps,avgDelayMs,packetLossPercent\n";

    double measurementTime = simTime - appStartTime;

    for (auto const& flow : stats)
    {
        FlowId flowId = flow.first;
        FlowMonitor::FlowStats st = flow.second;
        Ipv4FlowClassifier::FiveTuple tuple = classifier->FindFlow(flowId);

        double throughputMbps = 0.0;
        double avgDelayMs = 0.0;
        double packetLossPercent = 0.0;

        if (measurementTime > 0)
        {
            throughputMbps = (st.rxBytes * 8.0) / measurementTime / 1000000.0;
        }

        if (st.rxPackets > 0)
        {
            avgDelayMs = (st.delaySum.GetSeconds() / st.rxPackets) * 1000.0;
        }

        if (st.txPackets > 0)
        {
            packetLossPercent =
                ((st.txPackets - st.rxPackets) * 100.0) / st.txPackets;
        }

        flowCsv << flowId << ","
                << tuple.sourceAddress << ","
                << tuple.destinationAddress << ","
                << st.txPackets << ","
                << st.rxPackets << ","
                << st.lostPackets << ","
                << std::fixed << std::setprecision(6) << throughputMbps << ","
                << avgDelayMs << ","
                << packetLossPercent << "\n";

        totalTxPackets += st.txPackets;
        totalRxPackets += st.rxPackets;
        totalLostPackets += st.lostPackets;
        totalRxBytes += st.rxBytes;
        totalDelaySeconds += st.delaySum.GetSeconds();
    }

    flowCsv.close();

    /*
     * Tính kết quả tổng hợp cho toàn bộ kịch bản.
     */
    double totalThroughputMbps = 0.0;
    double avgDelayMs = 0.0;
    double packetLossPercent = 0.0;
    double pdrPercent = 0.0;

    if (measurementTime > 0)
    {
        totalThroughputMbps =
            (totalRxBytes * 8.0) / measurementTime / 1000000.0;
    }

    if (totalRxPackets > 0)
    {
        avgDelayMs = (totalDelaySeconds / totalRxPackets) * 1000.0;
    }

    if (totalTxPackets > 0)
    {
        packetLossPercent =
            ((totalTxPackets - totalRxPackets) * 100.0) / totalTxPackets;

        pdrPercent = (totalRxPackets * 100.0) / totalTxPackets;
    }

    /*
     * Ghi kết quả tổng hợp vào CSV.
     *
     * Đã sửa:
     * - Trước đây chỉ kiểm tra file có tồn tại hay không.
     * - Nếu file được tạo rỗng bởi overwriteSummary, chương trình không ghi header.
     * - Bây giờ kiểm tra cả trường hợp file rỗng.
     */
    bool needHeader = ShouldWriteHeader(summaryCsv);

    std::ofstream summary(summaryCsv, std::ios::app);

    if (needHeader)
    {
        summary << "numNodes,simTime,appStartTime,packetSize,appRate,"
                << "totalTxPackets,totalRxPackets,totalLostPackets,"
                << "throughputMbps,avgDelayMs,packetLossPercent,pdrPercent\n";
    }

    summary << numNodes << ","
            << simTime << ","
            << appStartTime << ","
            << packetSize << ","
            << appRate << ","
            << totalTxPackets << ","
            << totalRxPackets << ","
            << totalLostPackets << ","
            << std::fixed << std::setprecision(6)
            << totalThroughputMbps << ","
            << avgDelayMs << ","
            << packetLossPercent << ","
            << pdrPercent << "\n";

    summary.close();

    /*
     * In kết quả ra terminal để dễ trình bày với giáo viên.
     */
    std::cout << "Nodes              : " << numNodes << "\n";
    std::cout << "Total Tx Packets   : " << totalTxPackets << "\n";
    std::cout << "Total Rx Packets   : " << totalRxPackets << "\n";
    std::cout << "Lost Packets       : " << totalLostPackets << "\n";
    std::cout << "Throughput         : " << totalThroughputMbps << " Mbps\n";
    std::cout << "Average Delay      : " << avgDelayMs << " ms\n";
    std::cout << "Packet Loss        : " << packetLossPercent << " %\n";
    std::cout << "PDR                : " << pdrPercent << " %\n";
    std::cout << "Summary CSV        : " << summaryCsv << "\n";
    std::cout << "Per-flow CSV       : " << flowFilename.str() << "\n";

    /*
     * Dọn tài nguyên simulator.
     */
    Simulator::Destroy();
}

int
main(int argc, char* argv[])
{
    /*
     * Các tham số mặc định.
     * Giáo viên có thể yêu cầu đổi các thông số này.
     * Ta không cần sửa code, chỉ cần truyền tham số khi chạy.
     */
    uint32_t numNodes = 10;
    uint32_t minNodes = 2;
    uint32_t maxNodes = 30;
    uint32_t stepNodes = 2;

    double simTime = 10.0;
    double appStartTime = 1.0;
    double nodeDistance = 5.0;

    uint32_t packetSize = 1024;
    std::string appRate = "1Mbps";

    bool runAll = false;
    bool enablePcap = false;
    bool overwriteSummary = true;

    std::string summaryCsv = "csma-ca-summary.csv";
    std::string flowCsvPrefix = "csma-ca-flows";

    /*
     * Cho phép đổi tham số từ command line.
     */
    CommandLine cmd(__FILE__);

    cmd.AddValue("numNodes", "Number of wifi ad-hoc nodes", numNodes);
    cmd.AddValue("minNodes", "Minimum number of nodes when runAll=1", minNodes);
    cmd.AddValue("maxNodes", "Maximum number of nodes when runAll=1", maxNodes);
    cmd.AddValue("stepNodes", "Step size for node count when runAll=1", stepNodes);

    cmd.AddValue("simTime", "Total simulation time in seconds", simTime);
    cmd.AddValue("appStartTime", "Application start time in seconds", appStartTime);
    cmd.AddValue("nodeDistance", "Distance between nodes in meters", nodeDistance);

    cmd.AddValue("packetSize", "UDP packet size in bytes", packetSize);
    cmd.AddValue("appRate", "Application data rate per sender, e.g., 1Mbps", appRate);

    cmd.AddValue("runAll", "Run all scenarios from minNodes to maxNodes", runAll);
    cmd.AddValue("enablePcap", "Enable PCAP tracing", enablePcap);
    cmd.AddValue("overwriteSummary", "Overwrite summary CSV at program start", overwriteSummary);

    cmd.AddValue("summaryCsv", "Summary CSV output file", summaryCsv);
    cmd.AddValue("flowCsvPrefix", "Prefix for per-flow CSV files", flowCsvPrefix);

    cmd.Parse(argc, argv);

    /*
     * Nếu overwriteSummary = true thì xóa nội dung CSV cũ.
     * Điều này giúp tránh bị lẫn kết quả cũ và mới.
     */
    if (overwriteSummary)
    {
        std::ofstream clearFile(summaryCsv);
        clearFile.close();
    }

    /*
     * Chế độ 1: chạy hàng loạt từ minNodes đến maxNodes.
     * Ví dụ: 2, 4, 6, ..., 30 node.
     */
    if (runAll)
    {
        for (uint32_t n = minNodes; n <= maxNodes; n += stepNodes)
        {
            RunOneScenario(n,
                           simTime,
                           appStartTime,
                           packetSize,
                           appRate,
                           nodeDistance,
                           summaryCsv,
                           flowCsvPrefix,
                           enablePcap);
        }
    }
    /*
     * Chế độ 2: chạy một kịch bản duy nhất với numNodes.
     */
    else
    {
        RunOneScenario(numNodes,
                       simTime,
                       appStartTime,
                       packetSize,
                       appRate,
                       nodeDistance,
                       summaryCsv,
                       flowCsvPrefix,
                       enablePcap);
    }

    return 0;
}