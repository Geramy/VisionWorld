import SwiftUI

/// The messages with one friend, one group or everyone nearby, and a field to write in.
struct ConversationView: View {
    let audience: VWAudience
    let isGuest: Bool
    let lines: [VWChatLine]

    @Environment(Entrance.self) private var entrance
    @State private var typed = ""
    @State private var reported: ReportedPerson?

    /// As MessageText has it.
    private static let mostCharacters = 500
    /// Keeps clear of the round corners of the window.
    private static let margin: CGFloat = 28

    var body: some View {
        VStack(spacing: 0) {
            messages
            Divider()
            if isGuest {
                Text("You are here as a guest and can only read. Leave the world and enter it again to be yourself. If that does not help, restart the \(DeviceWords.name) and unlock it first.")
                    .foregroundStyle(.secondary)
                    .padding(Self.margin)
            } else {
                field
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.chat.id,
                                  rows: isGuest ? [] : ["send"])
        .sheet(item: $reported) { ReportView(person: $0, audience: audience) }
        .onAppear(perform: read)
        .onChange(of: lines.last?.number, read)
    }

    private var messages: some View {
        ScrollView {
            LazyVStack(alignment: .leading, spacing: 16) {
                ForEach(lines, id: \.number) { line in
                    ChatLineView(line: line)
                        .contextMenu {
                            if line.from != 0 { options(for: line) }
                        }
                }
            }
            .padding(.horizontal, Self.margin)
            .padding(.vertical)
        }
        .defaultScrollAnchor(.bottom)
        .overlay {
            if lines.isEmpty {
                ContentUnavailableView(
                    "No messages yet", systemImage: "bubble.left",
                    description: whoReadsIt)
            }
        }
    }

    private var whoReadsIt: Text {
        switch audience.kind {
        case .friend: Text("This goes only to your friend. A message waits up to 30 days until it is read.")
        case .group: Text("This goes to everyone in the group. A message waits up to 30 days until it is read.")
        default: Text("People within 25 metres read what you write here. It is not kept.")
        }
    }

    @ViewBuilder
    private func options(for line: VWChatLine) -> some View {
        Button("Do not show their messages", systemImage: "speaker.slash") {
            entrance.engine.chat.mute(line.from, true)
        }
        Button("Report", systemImage: "exclamationmark.bubble", role: .destructive) {
            reported = ReportedPerson(id: line.from, name: line.name)
        }
    }

    private var field: some View {
        HStack(alignment: .bottom) {
            // The system's keyboard has a key for speaking instead.
            TextField("Message", text: $typed, axis: .vertical)
                .lineLimit(1...4)
                .font(.title3)
                .textFieldStyle(.plain)
                .padding(.horizontal, 20)
                .frame(minHeight: 60)
                .background(.black.opacity(0.35), in: .rect(cornerRadius: 24))
                .onSubmit(send)
                .phoneMayType(
                    into: $typed, while: reported == nil && entrance.menu.reported == nil,
                    PhoneField(label: receiver, hasManyLines: true, receiver: audience.id, button: .send, press: send))
            if typed.count > Self.mostCharacters - 50 {
                Text("\(Self.mostCharacters - typed.unicodeScalars.count)")
                    .monospacedDigit()
                    .foregroundStyle(.secondary)
            }
            Button("Send", systemImage: "arrow.up", action: send)
                .controllerMenuAction("send", activate: send)
                .labelStyle(.iconOnly)
                .controlSize(.large)
                .disabled(!canSend)
        }
        .padding([.horizontal, .bottom], Self.margin)
        .padding(.top)
    }

    private var receiver: String {
        let friends = entrance.engine.friends
        return switch audience.kind {
        case .friend: "Message to " + (friends.everyone.first { $0.person == audience.number }?.name ?? "a friend")
        case .group: "Message to " + (friends.groups.all.first { $0.number == audience.number }?.name ?? "the group")
        default: "Message to everyone nearby"
        }
    }

    private var canSend: Bool {
        !typed.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty
            && typed.unicodeScalars.count <= Self.mostCharacters
    }

    private func send() {
        if canSend, entrance.engine.chat.write(typed, to: audience) {
            typed = ""
        }
    }

    private func read() {
        entrance.engine.chat.read(with: audience)
    }
}

private struct ChatLineView: View {
    let line: VWChatLine

    @State private var isUncovered = false

    private var isOwn: Bool { line.from == 0 }

    var body: some View {
        VStack(alignment: isOwn ? .trailing : .leading, spacing: 4) {
            HStack {
                // Others chose the names and texts, so none of it is read as markup.
                isOwn ? Text("You") : Text(verbatim: line.name)
                if let sentAt = line.sentAt {
                    Text(sentAt, style: .time).fontWeight(.regular)
                }
            }
            .font(.headline)
            .foregroundStyle(.secondary)
            if !line.text.isEmpty {
                Text(verbatim: isUncovered ? line.text : line.coveredText ?? line.text)
                    .font(.title3)
                if line.coveredText != nil {
                    Button(isUncovered ? "Cover the rude words" : "Show the rude words") {
                        isUncovered.toggle()
                    }
                    .buttonStyle(.borderless)
                }
            }
            if let problem = line.problem {
                Label(LocalizedStringKey(problem), systemImage: "exclamationmark.circle")
                    .font(.callout)
                    .foregroundStyle(.orange)
            }
        }
        .frame(maxWidth: .infinity, alignment: isOwn ? .trailing : .leading)
        .accessibilityElement(children: line.coveredText == nil ? .combine : .contain)
    }
}
