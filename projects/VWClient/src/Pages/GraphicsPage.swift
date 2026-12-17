import SwiftUI

extension MenuPage {
    static let graphics = MenuPage("graphics", title: "Graphics", symbol: "slider.horizontal.3", isListed: false) {
        GraphicsPage()
    }
}

/// How finely the world is drawn on this device. Changes are seen at once.
private struct GraphicsPage: View {
    @Environment(Entrance.self) private var entrance
    @AppStorage("GraphicsOwn") private var isOwn = false
    @AppStorage("RendererBackend") private var rendererBackend = "loom"
    @AppStorage("LoomHardwareRt") private var loomHardwareRt = true
    @AppStorage("LoomCompactBvh") private var loomCompactBvh = false
    @State private var isLate = false

    private var availableBackends: [String] {
        var list: [String] = []
        if VWGraphics.loomAvailable { list.append("loom") }
        if VWGraphics.metalRtAvailable { list.append("metal_rt") }
        list.append("metal")
        return list
    }

    private var activeBackend: String {
        availableBackends.contains(rendererBackend) ? rendererBackend : (availableBackends.first ?? "metal")
    }

    private var backendSelection: Binding<String> {
        Binding(get: { activeBackend }, set: { rendererBackend = $0 })
    }

    private var rows: [String] {
        var base: [String] = []
        if VWGraphics.loomAvailable || VWGraphics.metalRtAvailable {
            base.append("renderer")
            if activeBackend == "loom" {
                if VWGraphics.loomHardwareRtAvailable {
                    base.append("loom_hardware_rt")
                }
                base.append("loom_compact_bvh")
            }
        }
        base.append("automatic")
        guard isOwn else { return base }
        return base + (isLate ? ["lower"] : []) +
            GraphicsWords.all.map { VWGraphics.setting(of: $0.kind) }
    }

    var body: some View {
        Form {
            if VWGraphics.loomAvailable || VWGraphics.metalRtAvailable {
                Section {
                    Picker("Renderer", selection: backendSelection) {
                        if VWGraphics.loomAvailable {
                            Text("Loom").tag("loom")
                        }
                        if VWGraphics.metalRtAvailable {
                            Text("Metal RT").tag("metal_rt")
                        }
                        Text("Metal").tag("metal")
                    }
                    .controllerMenuAction("renderer") {
                        let list = availableBackends
                        let idx = list.firstIndex(of: activeBackend) ?? 0
                        rendererBackend = list[(idx + 1) % list.count]
                    }
                    if activeBackend == "loom" {
                        if VWGraphics.loomHardwareRtAvailable {
                            Toggle("Hardware RT Support", isOn: $loomHardwareRt)
                                .controllerMenuAction("loom_hardware_rt") { loomHardwareRt.toggle() }
                        }
                        Toggle("Compact Quantized BVH", isOn: $loomCompactBvh)
                            .controllerMenuAction("loom_compact_bvh") { loomCompactBvh.toggle() }
                    }
                } footer: {
                    Text("Loom is the primary GPU compute ray-traced renderer (Apple M5 / AMD Strix Halo), Metal RT uses native Metal hardware ray tracing, and Metal uses classic rasterization.")
                }
            }
            Section {
                Toggle("Automatic", isOn: Binding { !isOwn } set: { isOwn = !$0 })
                    .controllerMenuAction("automatic") { isOwn.toggle() }
            } footer: {
                Text("The app chooses what runs smoothly on this \(DeviceWords.name). Switch it off to choose yourself. Your choice stays on this \(DeviceWords.name).")
            }
            if isOwn {
                if isLate {
                    OneStepLowerSection()
                }
                ForEach(GraphicsWords.all) { GraphicsSliderSection(words: $0) }
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.graphics.id, rows: rows)
        .task {
            while !Task.isCancelled {
                isLate = entrance.stage == .inside && VWGraphics.picturesComeLate
                try? await Task.sleep(for: .seconds(1))
            }
        }
    }
}

/// Offers less when the device cannot keep up.
private struct OneStepLowerSection: View {
    private func lower() { VWGraphics.goOneStepLower() }

    var body: some View {
        Section {
            Button("Go one step lower", action: lower)
                .controllerMenuAction("lower", activate: lower)
        } footer: {
            Text("Your choice is more than this \(DeviceWords.name) can draw in time here, so pictures come late.")
        }
    }
}
