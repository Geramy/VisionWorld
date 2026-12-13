import SwiftUI

/// Asks for a name and a look, next to the figure that shows it.
struct LookStep: View {
    let finish: (WelcomeEnd) -> Void

    @Environment(Entrance.self) private var entrance
    @AppStorage("DisplayName") private var name = ""
    @State private var model: LookModel?
    @State private var changesMore = false

    private var editor: VWAvatarEditor { entrance.engine.avatarEditor }

    var body: some View {
        GeometryReader { window in
            let isWide = window.size.width > window.size.height
            let layout = isWide ? AnyLayout(HStackLayout(spacing: 24)) : AnyLayout(VStackLayout(spacing: 12))
            layout {
                figure
                    .frame(width: isWide ? window.size.width * 0.38 : nil,
                           height: isWide ? nil : window.size.height * 0.38)
                VStack(spacing: 16) {
                    if changesMore { details } else { start }
                    WelcomeButtons(finish: leave)
                }
            }
        }
        .padding(24)
        .hasWayOut { leave(.leave) }
        .task {
            let model = LookModel(editor: editor, offersSkins: false)
            self.model = model
            if let part = WelcomeDrill.part {
                model.part = part
                changesMore = true
            }
            await model.run()
        }
        .task {
            await WelcomeDrill.run { person in
                model?.change { $0.choose(person: person) }
            } leave: {
                leave(.next)
            }
        }
        .onDisappear { model?.end() }
    }

    private var figure: some View {
        VStack(spacing: 4) {
            FigureView(editor: editor, showsFace: showsFace)
                // The shoulders reach these edges.
                .mask(LinearGradient(colors: [.black, .black, .black, .black, .black, .black, fading], startPoint: .top, endPoint: .bottom))
                .mask(LinearGradient(colors: [fading, .black, .black, .black, .black, .black, fading], startPoint: .leading, endPoint: .trailing))
                .overlay {
                    if model?.state == nil { ProgressView() }
                }
            Text("\(DeviceWords.drag) to turn").font(.caption).foregroundStyle(Welcome.sideWords)
        }
    }

    private var fading: Color { showsFace ? .clear : .black }

    private var showsFace: Bool { changesMore && model?.part == .face }

    private var start: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                Text("Welcome")
                    .font(.largeTitle.bold())
                    .accessibilityAddTraits(.isHeader)
                Text("What should others call you, and how do you want to look? You can change both at any time.")
                    .foregroundStyle(Welcome.sideWords)
                    .fixedSize(horizontal: false, vertical: true)
                VStack(alignment: .leading, spacing: 6) {
                    NameField().frame(maxWidth: .infinity)
                    Text("Without a name, others see “\(VWWorldEngine.nameOthersSee(for: ""))”.")
                        .font(.footnote)
                        .foregroundStyle(Welcome.sideWords)
                        .opacity(name.isEmpty ? 1 : 0)
                }
                PortraitGrid(people: model?.people ?? Portraits.people, chosen: model?.state?.person) { person in
                    model?.change { $0.choose(person: person) }
                }
                HStack(spacing: 12) {
                    Button("Change more", systemImage: "slider.horizontal.3") { changesMore = true }
                    Button("Surprise me", systemImage: "dice") { model?.change { $0.surprise() } }
                }
                .buttonStyle(.bordered)
                .disabled(model?.state == nil)
            }
            .padding(4)
        }
        .scrollBounceBehavior(.basedOnSize)
        .showsWhenThereIsMore(darkens: false)
    }

    @ViewBuilder private var details: some View {
        if let model, let state = model.state {
            HStack {
                Button("All people", systemImage: "chevron.left") { changesMore = false }
                Spacer()
                Button("Undo", systemImage: "arrow.uturn.backward") { model.change { $0.undo() } }
                    .disabled(!state.canUndo)
            }
            .buttonStyle(.bordered)
            LookPartPicker(model: model).labelsHidden()
            Form {
                LookSections(model: model, state: state)
                    #if os(iOS)
                    .listRowBackground(Color.white.opacity(0.1))
                    #endif
            }
                .formStyle(.grouped)
                .scrollContentBackground(.hidden)
                .environment(\.defaultMinListRowHeight, 44)
                .showsWhenThereIsMore(darkens: false)
        }
    }

    /// The look counts from now on, also for someone who goes straight in.
    private func leave(_ end: WelcomeEnd) {
        model?.change { $0.save() }
        finish(end)
    }
}
