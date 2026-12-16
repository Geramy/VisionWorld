import SwiftUI

extension MenuPage {
    static let edit = MenuPage(
        "edit", title: "Edit Object", symbol: "slider.horizontal.3",
        isOnlyInWorld: true, isListed: false
    ) { ObjectEditPage() }
}

private enum EditTab: String, CaseIterable, Identifiable {
    case general = "General"
    case physics = "Physics"
    case scripts = "Scripts"
    var id: String { rawValue }
}

/// Second Life–style Object Edit Mode inspector: stats (vertices/complexity), transform,
/// physics & collision checkboxes (Actual Mesh BVH vs Box), and Object Inventory / Contents folder.
private struct ObjectEditPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var tab: EditTab = .general
    @State private var loadedThing: UInt64 = 0
    @State private var posX = ""; @State private var posY = ""; @State private var posZ = ""
    @State private var sizeX = ""; @State private var sizeY = ""; @State private var sizeZ = ""
    @State private var yawDeg = ""; @State private var confirmDelete = false

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.35)) { _ in
            let obj = entrance.engine.objectEditor
            let script = entrance.engine.scriptEditor
            content(obj, script: script)
                .onAppear { syncFields(obj, force: true) }
                .onChange(of: obj.revision) { _, _ in syncFields(obj, force: false) }
        }
    }

    @ViewBuilder
    private func content(_ obj: VWObjectEditor, script: VWScriptEditor) -> some View {
        if !entrance.engine.isConnected {
            NotConnectedView(about: "Connect to a world to inspect and edit objects.")
        } else if !obj.exists {
            ContentUnavailableView(
                "No object selected",
                systemImage: "cube.transparent",
                description: Text("Right-click or long-pinch an object in the world and choose Edit.")
            )
        } else {
            VStack(spacing: 12) {
                header(obj)
                Picker("Inspector", selection: $tab) {
                    ForEach(EditTab.allCases) { Text($0.rawValue).tag($0) }
                }
                .pickerStyle(.segmented)
                switch tab {
                case .general:
                    ScrollView { generalTab(obj) }
                case .physics:
                    ScrollView { physicsTab(obj) }
                case .scripts:
                    ObjectContentsView(editor: script, canEditObject: obj.isOwn)
                        .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .topLeading)
                }
            }
            #if os(visionOS)
            .padding(18)
            .background {
                RoundedRectangle(cornerRadius: 20, style: .continuous).fill(.ultraThickMaterial)
                    .overlay(RoundedRectangle(cornerRadius: 20, style: .continuous).fill(Color.black.opacity(0.45)))
                    .overlay(RoundedRectangle(cornerRadius: 20, style: .continuous).strokeBorder(.white.opacity(0.16)))
            }
            .shadow(color: .black.opacity(0.45), radius: 20, y: 8)
            .padding(14)
            #else
            .padding(14)
            #endif
        }
    }

    private func header(_ obj: VWObjectEditor) -> some View {
        HStack(spacing: 10) {
            Image(systemName: obj.hasModel ? "cube.fill" : "shippingbox.fill")
                .font(.title2)
                .foregroundStyle(.cyan)
            VStack(alignment: .leading, spacing: 2) {
                Text(verbatim: "\(obj.name)  #\(obj.thingId)")
                    .font(.headline)
                Text(verbatim: obj.ownerName.isEmpty ? "Unowned" : "Owner: \(obj.ownerName)")
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }
            Spacer()
            if obj.hasModel && obj.collisionShape != .boundingBox && obj.collisionsEnabled {
                Label(obj.meshBvhLoaded ? "Mesh BVH" : "Loading Mesh", systemImage: "triangle.fill")
                    .font(.caption.bold())
                    .padding(.horizontal, 8).padding(.vertical, 4)
                    .background(.green.opacity(0.2), in: Capsule())
                    .foregroundStyle(.green)
            } else if !obj.collisionsEnabled {
                Label("Phantom", systemImage: "cube.transparent")
                    .font(.caption.bold())
                    .padding(.horizontal, 8).padding(.vertical, 4)
                    .background(.secondary.opacity(0.2), in: Capsule())
            }
        }
    }

    private func generalTab(_ obj: VWObjectEditor) -> some View {
        VStack(alignment: .leading, spacing: 14) {
            GroupBox("Mesh & Complexity") {
                LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible()), GridItem(.flexible())], spacing: 10) {
                    statTile("Vertices", value: "\(obj.vertices)")
                    statTile("Triangles", value: "\(obj.triangles)")
                    statTile("Complexity", value: "\(obj.complexity)", accent: complexityColor(obj.complexity))
                    statTile("Physics Tris", value: "\(obj.physicsTriangles)")
                    statTile("Materials", value: "\(obj.materials)")
                    statTile("Collision", value: collisionLabel(obj))
                }
                .padding(.top, 4)
            }
            GroupBox("Transform (metres / degrees)") {
                VStack(spacing: 8) {
                    xyzRow("Position", x: $posX, y: $posY, z: $posZ, disabled: !obj.isOwn)
                    xyzRow("Size", x: $sizeX, y: $sizeY, z: $sizeZ, disabled: !obj.isOwn)
                    HStack {
                        Text("Rotation (Yaw °)").font(.caption).frame(width: 110, alignment: .leading)
                        TextField("0", text: $yawDeg).textFieldStyle(.roundedBorder).disabled(!obj.isOwn)
                        if obj.isOwn {
                            Button("Apply") { applyTransform(obj) }.buttonStyle(.borderedProminent)
                        }
                    }
                }
                .padding(.top, 4)
            }
            if obj.isOwn {
                VStack(spacing: 8) {
                    HStack(spacing: 8) {
                        Button { obj.startMove(); entrance.closeMenu() } label: { Label("Move", systemImage: "move.3d") }
                        Button { obj.startTurn(); entrance.closeMenu() } label: { Label("Turn", systemImage: "arrow.triangle.2.circlepath") }
                        Button { obj.startResize(); entrance.closeMenu() } label: { Label("Size", systemImage: "arrow.up.left.and.arrow.down.right") }
                    }
                    .frame(maxWidth: .infinity)
                    Button(role: .destructive) { confirmDelete = true } label: {
                        Label("Take Away", systemImage: "trash").frame(maxWidth: .infinity)
                    }
                    .confirmationDialog("Remove this object from the world?", isPresented: $confirmDelete) {
                        Button("Take Away", role: .destructive) { obj.removeObject(); entrance.closeMenu() }
                    }
                }
                .buttonStyle(.bordered)
            }
        }
    }

    private func physicsTab(_ obj: VWObjectEditor) -> some View {
        VStack(alignment: .leading, spacing: 14) {
            GroupBox("Object Physics & Interaction") {
                VStack(alignment: .leading, spacing: 12) {
                    Toggle("Collisions Enabled", isOn: Binding(
                        get: { obj.collisionsEnabled },
                        set: { obj.setCollisionsEnabled($0, physicsEnabled: $0 ? obj.physicsEnabled : false) }
                    ))
                    .disabled(!obj.isOwn)

                    Toggle("Physics Enabled (Gravity & Forces)", isOn: Binding(
                        get: { obj.physicsEnabled },
                        set: { obj.setCollisionsEnabled(true, physicsEnabled: $0) }
                    ))
                    .disabled(!obj.isOwn || !obj.collisionsEnabled)

                    Toggle("Interactable (Grabbable / Hand Controls)", isOn: Binding(
                        get: { obj.interactable },
                        set: { obj.setInteractable($0) }
                    ))
                    .disabled(!obj.isOwn)

                    Divider()

                    VStack(alignment: .leading, spacing: 6) {
                        Text("Collision Shape").font(.subheadline.bold())
                        Picker("Collision Shape", selection: Binding(
                            get: { obj.collisionShape == .boundingBox ? VWCollisionShapeMode.boundingBox : .autoMesh },
                            set: { obj.setCollisionShape($0) }
                        )) {
                            Text("Actual Mesh (BVH)").tag(VWCollisionShapeMode.autoMesh)
                            Text("Bounding Box").tag(VWCollisionShapeMode.boundingBox)
                        }
                        .pickerStyle(.segmented)
                        .disabled(!obj.isOwn || !obj.collisionsEnabled)

                        Text(obj.collisionShape == .boundingBox
                             ? "Uses a simple solid outer box. Players cannot walk inside hollow interiors."
                             : "Collides against the mesh's actual triangles via SAH BVH (CPU + Metal/AMD GPU). Players can walk into hollow cockpits, cabins, and doorways.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    }
                }
                .padding(.top, 4)
            }
        }
    }

    private func statTile(_ title: String, value: String, accent: Color = .primary) -> some View {
        VStack(alignment: .leading, spacing: 2) {
            Text(title).font(.caption2).foregroundStyle(.secondary)
            Text(verbatim: value).font(.callout.monospacedDigit().bold()).foregroundStyle(accent)
        }
        .frame(maxWidth: .infinity, alignment: .leading)
        .padding(8)
        .background(.black.opacity(0.22), in: .rect(cornerRadius: 8))
    }

    private func xyzRow(_ label: String, x: Binding<String>, y: Binding<String>, z: Binding<String>, disabled: Bool) -> some View {
        HStack(spacing: 6) {
            Text(label).font(.caption).frame(width: 60, alignment: .leading)
            TextField("X", text: x).textFieldStyle(.roundedBorder).disabled(disabled)
            TextField("Y", text: y).textFieldStyle(.roundedBorder).disabled(disabled)
            TextField("Z", text: z).textFieldStyle(.roundedBorder).disabled(disabled)
        }
    }

    private func syncFields(_ obj: VWObjectEditor, force: Bool) {
        guard obj.exists, force || obj.thingId != loadedThing else { return }
        loadedThing = obj.thingId
        posX = String(format: "%.2f", obj.posX)
        posY = String(format: "%.2f", obj.posY)
        posZ = String(format: "%.2f", obj.posZ)
        sizeX = String(format: "%.2f", obj.sizeX)
        sizeY = String(format: "%.2f", obj.sizeY)
        sizeZ = String(format: "%.2f", obj.sizeZ)
        yawDeg = String(format: "%.1f", obj.yawDegrees)
    }

    private func applyTransform(_ obj: VWObjectEditor) {
        obj.applyTransformPosX(Float(posX) ?? obj.posX, posY: Float(posY) ?? obj.posY, posZ: Float(posZ) ?? obj.posZ,
                               sizeX: max(0.05, Float(sizeX) ?? obj.sizeX), sizeY: max(0.05, Float(sizeY) ?? obj.sizeY),
                               sizeZ: max(0.05, Float(sizeZ) ?? obj.sizeZ), yawDegrees: Float(yawDeg) ?? obj.yawDegrees)
    }

    private func collisionLabel(_ obj: VWObjectEditor) -> String {
        if !obj.collisionsEnabled { return "None" }
        return obj.collisionShape == .boundingBox ? "Box" : (obj.hasModel ? "Mesh BVH" : "Shape")
    }

    private func complexityColor(_ score: UInt32) -> Color {
        if score < 1500 { return .green }
        if score < 5000 { return .orange }
        return .red
    }
}
