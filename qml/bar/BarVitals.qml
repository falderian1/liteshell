import QtQuick
import QtQuick.Layouts

BarButton {
    id: root

    property bool showIcon: true
    property bool showTemps: true
    property bool shortLabels: false
    property bool showCpu: true
    property bool showGpu: true
    property bool showMem: true
    property bool showCpuTemp: true
    property bool showGpuTemp: true
    property bool showDisk: false
    property string memLabel: "MEM"
    property bool colorize: true

    readonly property bool hasMetrics: root.showCpu || root.showMem
        || (root.showGpu && vitals.hasGpu)
        || (root.showTemps && ((root.showCpu && root.showCpuTemp && vitals.cpuTemp >= 0)
            || (root.showGpu && root.showGpuTemp && vitals.hasGpu && vitals.gpuTemp >= 0)))

    function pct(value) {
        return Math.round(value) + "%"
    }

    function temp(value) {
        return " " + Math.round(value) + "\u00b0"
    }

    function usageColor(value) {
        if (!root.colorize)
            return root.fg
        if (value >= 90)
            return "#da4453"
        if (value >= 70)
            return "#f67400"
        return root.fg
    }

    function tempColor(value) {
        if (!root.colorize)
            return root.fg
        if (value >= 85)
            return "#da4453"
        if (value >= 70)
            return "#f67400"
        return root.fg
    }

    function span(text, color) {
        return "<font color=\"" + color + "\">" + text + "</font>"
    }

    function buildRichText() {
        const normal = String(root.fg)
        const sep = span("  ", normal)
        const cpuPart = root.showCpu
            ? span("CPU ", normal) + span(pct(vitals.cpuUsage),
                root.usageColor(vitals.cpuUsage))
              + ((root.showTemps && root.showCpuTemp && vitals.cpuTemp >= 0)
                 ? span(temp(vitals.cpuTemp), root.tempColor(vitals.cpuTemp)) : "")
            : ""
        const gpuPart = (root.showGpu && vitals.hasGpu)
            ? span("GPU ", normal) + span(pct(vitals.gpuUsage),
                root.usageColor(vitals.gpuUsage))
              + ((root.showTemps && root.showGpuTemp && vitals.gpuTemp >= 0)
                 ? span(temp(vitals.gpuTemp), root.tempColor(vitals.gpuTemp)) : "")
            : ""
        const memPart = root.showMem
            ? span(root.memLabel + " ", normal) + span(pct(vitals.memUsage),
                root.usageColor(vitals.memUsage))
            : ""
        if (root.showDisk) {
            const diskPart = span("DISK ", normal)
                + span(pct(vitals.diskUsage),
                       root.usageColor(vitals.diskUsage))
            return [memPart, diskPart, cpuPart, gpuPart]
                .filter(function(p) { return p.length > 0 }).join(sep)
        }
        return [cpuPart, gpuPart, memPart]
            .filter(function(p) { return p.length > 0 }).join(sep)
    }

    visible: appConfig.showVitals && root.hasMetrics
    icon: root.showIcon ? "utilities-system-monitor" : ""
    text: ""
    richText: root.buildRichText()
    onClicked: shell.togglePopupAt("vitals", Screen.name,
                                   mapToGlobal(Qt.point(0, 0)).x, width)
}
