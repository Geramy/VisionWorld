import LocalAuthentication
import SwiftUI

extension MenuPage {
    static let phone = MenuPage("phone", title: "My phone", symbol: "iphone") { PhonePage() }
}

/// Pairs the person's own phone with these glasses, and takes it away again.
private struct PhonePage: View {
    @Environment(Entrance.self) private var entrance
    @State private var isOpening = false
    @State private var isLocked = false
    @State private var isShown = false

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.25)) { _ in
            let news = entrance.phones.news
            if let number = news.number {
                NumberCheck(number: number, answer: entrance.phones.answer)
            } else {
                form(news)
            }
        }
        // Whoever goes away has not said yes.
        .onAppear { isShown = true }
        .onDisappear {
            isShown = false
            entrance.phones.closePage()
        }
    }

    private func form(_ news: VWMyPhonesNews) -> some View {
        Form {
            Section {
                if news.isPageOpen {
                    LabeledContent("Waiting for your phone") { ProgressView() }
                    Button("Stop", action: entrance.phones.closePage)
                } else {
                    Button("Pair a phone", systemImage: "iphone.radiowaves.left.and.right", action: open)
                        .disabled(isOpening || news.phones.count >= 5)
                }
            } footer: {
                Text(hint(news))
            }
            if !news.phones.isEmpty {
                Section("Paired") {
                    ForEach(news.phones, id: \.name) { phone in
                        PairedDeviceRow(device: phone) { entrance.phones.remove(phone) }
                    }
                }
            }
        }
    }

    private func hint(_ news: VWMyPhonesNews) -> LocalizedStringKey {
        if isLocked { return "Only the owner of these glasses can pair a phone." }
        if news.isPageOpen {
            return "Open Nexus Vision World on your phone and touch \u{201C}Pair with your glasses\u{201D}. Both must be on the same Wi-Fi. Glasses without a passcode let anybody who wears them pair a phone."
        }
        return switch news.end {
        case .paired: "Your phone is paired. It connects by itself when it is near."
        case .tooLate: "That took too long. Please try again."
        case .lost: "The phone is gone. Please try again."
        case .meddled: "Something disturbed the pairing. Nothing was paired. Please try again."
        case .declined: "Nothing was paired."
        case .notKept: "These glasses could not save the pairing. Please remove it on the phone and try again."
        default: "A paired phone knows by itself when you are here with your glasses."
        }
    }

    private func open() {
        isOpening = true
        Task {
            isLocked = await !Self.isOwner()
            isOpening = false
            // They may have left while they were asked.
            if !isLocked, isShown { entrance.phones.openPage() }
        }
    }

    /// Glasses without a passcode cannot tell, and let everybody in.
    private static func isOwner() async -> Bool {
        let context = LAContext()
        var problem: NSError?
        guard context.canEvaluatePolicy(.deviceOwnerAuthentication, error: &problem) else {
            return problem?.code == LAError.passcodeNotSet.rawValue
        }
        let reason = String(localized: "Pair a phone with these glasses")
        return await (try? context.evaluatePolicy(.deviceOwnerAuthentication, localizedReason: reason)) ?? false
    }
}

/// Asks what the person's phone says. No is what they say without thinking.
private struct NumberCheck: View {
    let number: String
    let answer: (Bool) -> Void

    var body: some View {
        VStack(spacing: 24) {
            Text("Type this number on your phone")
            Text(number)
                .font(.system(size: 72, weight: .semibold, design: .rounded).monospacedDigit())
                .accessibilityLabel(number.map(String.init).joined(separator: " "))
            Text("Choose Yes only if YOUR phone says that the number is right.")
                .multilineTextAlignment(.center)
                .foregroundStyle(.secondary)
            HStack(spacing: 24) {
                Button("Yes, my phone says so") { answer(true) }
                Button("No") { answer(false) }
                    .buttonStyle(.borderedProminent)
                    .keyboardShortcut(.defaultAction)
            }
        }
        .padding(32)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
    }
}
