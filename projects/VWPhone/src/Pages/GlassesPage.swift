import SwiftUI

/// Pairs the phone with the person's glasses, and takes them away again.
struct GlassesPage: View {
    let model: ModeModel
    @Environment(\.dismiss) private var dismiss
    @State private var typed = ""
    @FocusState private var isTyping: Bool

    var body: some View {
        NavigationStack {
            Form {
                switch model.glasses.step {
                case .asksForNumber: numberSection
                case .waitsForYes:
                    Situation(symbol: "checkmark.circle.fill", title: "The number is right",
                              detail: "Now look at your glasses and choose \u{201C}Yes, my phone says so\u{201D}.")
                        .frame(maxWidth: .infinity)
                        .padding(.vertical, 24)
                case .waiting: LabeledContent("Talking to your glasses") { ProgressView() }
                default: startSection
                }
                if !model.glasses.glasses.isEmpty { pairedSection }
            }
            .navigationTitle("My glasses")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar { Button(isPairing ? "Cancel" : "Done") { dismiss() } }
        }
        // Leaving the page ends the pairing, so nobody should do it by accident.
        .interactiveDismissDisabled(isPairing)
        .onAppear(perform: model.link.openPage)
        .onDisappear(perform: model.link.closePage)
        .onChange(of: model.glasses.step) { _, step in
            typed = ""
            isTyping = step == .asksForNumber
        }
        .onChange(of: model.glasses.end) { _, end in
            // The home page says what comes next.
            if end == .paired { dismiss() }
        }
    }

    private var isPairing: Bool { model.glasses.step != .none }

    private var startSection: some View {
        Section {
            Button("Pair with your glasses", systemImage: "vision.pro", action: model.link.beginPairing)
                .disabled(!model.glasses.mayLook)
        } footer: {
            Text(hint)
        }
    }

    private var numberSection: some View {
        Section {
            TextField("Number", text: $typed)
                .keyboardType(.numberPad)
                .font(.title.monospacedDigit())
                .focused($isTyping)
                .onChange(of: typed) { _, text in
                    let digits = text.filter { ("0"..."9").contains($0) }
                    guard digits.count >= 6, let number = Int(digits.prefix(6)) else { return }
                    typed = ""
                    model.link.type(number)
                }
        } header: {
            Text("Type the number that your glasses show")
        } footer: {
            if model.glasses.wrongNumbers > 0 {
                Text("That is not the number. If you typed what your glasses show, choose No on the glasses.")
            }
        }
    }

    private var pairedSection: some View {
        Section {
            ForEach(model.glasses.glasses, id: \.name) { glasses in
                PairedDeviceRow(device: glasses) { model.link.remove(glasses) }
            }
        } header: {
            Text("Paired")
        } footer: {
            if model.glasses.isRefused {
                Text("Cannot connect. If you removed this \(DeviceWords.name) on the glasses, pair it again.")
            } else if SeenInTheWorld.isPossible {
                SeenInTheWorld()
            }
        }
    }

    private var hint: LocalizedStringKey {
        if !model.glasses.mayLook {
            return "To find your glasses, turn on Local Network for Nexus Vision World in Settings."
        }
        switch model.glasses.refusal {
        case .noGlasses:
            return "No glasses found. On your glasses, open My phone in the menu and choose \u{201C}Pair a phone\u{201D}. Both must be on the same Wi-Fi."
        case .severalGlasses:
            return "More than one pair of glasses wants to be paired here. Please wait until only yours does."
        case .noAnswer: return "Your glasses do not answer. Please try again."
        case .tooManyTries: return "Too many tries. Close this page and open it again."
        default: break
        }
        return switch model.glasses.end {
        case .paired: "Your glasses are paired. This \(DeviceWords.name) connects by itself when they are near."
        case .declined: "Nothing was paired. If your glasses still show a number, choose No there."
        case .tooLate: "That took too long. Please try again."
        case .lost: "The connection broke off. Please try again."
        case .notKept: "This \(DeviceWords.name) could not save the pairing. Please remove it on the glasses and try again."
        case .meddled: "Something disturbed the pairing. Nothing was paired. Choose No on your glasses and try again."
        default: "On your glasses, open My phone in the menu and choose \u{201C}Pair a phone\u{201D}."
        }
    }
}
