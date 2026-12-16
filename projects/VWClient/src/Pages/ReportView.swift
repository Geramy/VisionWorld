import SwiftUI

struct ReportedPerson: Identifiable {
    let id: VWPersonNumber
    let name: String
    /// What they built, when the report is about that. 0 when it is about them.
    var thing: VWThingNumber = 0

    var isAboutThing: Bool { thing != 0 }
    /// Somebody whose name has not arrived.
    var shownName: String { name.isEmpty ? String(localized: "The owner") : name }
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
        let messages = person.isAboutThing ? [] : entrance.engine.chat.evidence(about: person.id, with: audience)
        NavigationStack {
            Form {
                Picker("What is wrong", selection: $reason) {
                    Text("Insults or hate").tag(VWReportReason.insults)
                    Text("Threats").tag(VWReportReason.threats)
                    Text("Sexual").tag(VWReportReason.sexual)
                    Text("A child is in danger").tag(VWReportReason.children)
                    Text("Advertising").tag(VWReportReason.advertising)
                    if !person.isAboutThing {
                        Text("Their name").tag(VWReportReason.name)
                        Text("How they behave").tag(VWReportReason.behaviour)
                    }
                    Text("Something else").tag(VWReportReason.other)
                }
                Toggle(person.isAboutThing ? "Also block \(person.shownName)" : "Also block them", isOn: $blocks)
                Section {
                    ForEach(messages.indices, id: \.self) { Text(verbatim: messages[$0]) }
                } header: {
                    if person.isAboutThing {
                        Text("What the thing looks like goes along, and who brought it")
                    } else {
                        Text(messages.isEmpty ? "No messages go along" : "These messages go along")
                    }
                } footer: {
                    Text("Those who run the world read the report, with both your names. It is kept for up to 90 days. \(person.shownName) is not told.")
                        .font(.callout)
                        .foregroundStyle(.primary)
                }
            }
            .formStyle(.grouped)
            .navigationTitle(person.isAboutThing ? "Report this thing of \(person.shownName)" : "Report \(person.name)")
            .fitsASheet()
            .toolbar {
                ToolbarItem(placement: .cancellationAction) { Button("Cancel") { dismiss() } }
                ToolbarItem(placement: .confirmationAction) { Button("Report", action: send) }
            }
        }
    }

    private func send() {
        if person.isAboutThing {
            entrance.engine.chat.report(thing: person.thing, of: person.id, reason: reason)
        } else {
            entrance.engine.chat.report(person.id, with: audience, reason: reason)
        }
        if blocks {
            entrance.engine.friends.block(person.id, name: person.name)
        }
        dismiss()
    }
}
