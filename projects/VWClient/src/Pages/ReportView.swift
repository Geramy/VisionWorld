import SwiftUI

struct ReportedPerson: Identifiable {
    let id: VWPersonNumber
    let name: String
}

/// Tells those who run the world about someone, and shows before what they get.
struct ReportView: View {
    let person: ReportedPerson
    let audience: VWAudience

    @Environment(Entrance.self) private var entrance
    @Environment(\.dismiss) private var dismiss
    @State private var reason = VWReportReason.insults
    @State private var blocks = true

    var body: some View {
        let messages = entrance.engine.chat.evidence(about: person.id, with: audience)
        NavigationStack {
            Form {
                Picker("What is wrong", selection: $reason) {
                    Text("Insults or hate").tag(VWReportReason.insults)
                    Text("Threats").tag(VWReportReason.threats)
                    Text("Sexual").tag(VWReportReason.sexual)
                    Text("A child is in danger").tag(VWReportReason.children)
                    Text("Advertising").tag(VWReportReason.advertising)
                    Text("Their name").tag(VWReportReason.name)
                    Text("How they behave").tag(VWReportReason.behaviour)
                    Text("Something else").tag(VWReportReason.other)
                }
                Toggle("Also block them", isOn: $blocks)
                Section {
                    ForEach(messages.indices, id: \.self) { Text(verbatim: messages[$0]) }
                } header: {
                    Text(messages.isEmpty ? "No messages go along" : "These messages go along")
                } footer: {
                    Text("Those who run the world read the report, with both your names. It is kept for up to 90 days. \(person.name) is not told.")
                        .font(.callout)
                        .foregroundStyle(.primary)
                }
            }
            .formStyle(.grouped)
            .navigationTitle("Report \(person.name)")
            .toolbar {
                ToolbarItem(placement: .cancellationAction) { Button("Cancel") { dismiss() } }
                ToolbarItem(placement: .confirmationAction) { Button("Report", action: send) }
            }
        }
    }

    private func send() {
        entrance.engine.chat.report(person.id, with: audience, reason: reason)
        if blocks {
            entrance.engine.friends.block(person.id, name: person.name)
        }
        dismiss()
    }
}
