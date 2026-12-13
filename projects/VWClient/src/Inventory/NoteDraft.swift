import Foundation

/// A note while the player writes it.
struct NoteDraft: Identifiable {
    /// As the server has it, in UTF-8.
    static let mostBytes = 4096

    /// Nothing for a new one.
    let number: VWEntryNumber?
    /// For a new one.
    let folder: VWEntryNumber
    var name: String
    var text: String
    /// It can only be read.
    let isLocked: Bool
    let oldName: String
    let oldText: String

    var id: VWEntryNumber { number ?? 0 }

    init(
        number: VWEntryNumber?, folder: VWEntryNumber, name: String, text: String,
        isLocked: Bool = false
    ) {
        self.number = number
        self.folder = folder
        self.name = name
        self.text = text
        self.isLocked = isLocked
        oldName = name
        oldText = text
    }

    var hasChanged: Bool { name != oldName || text != oldText }
    var bytesLeft: Int { Self.mostBytes - text.utf8.count }

    /// With the first line for a name when the player gave none.
    var named: NoteDraft {
        guard name.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty else { return self }
        var draft = self
        let firstLine = text.split(whereSeparator: \.isNewline).first.map(String.init) ?? ""
        let short = String(firstLine.prefix(30)).trimmingCharacters(in: .whitespaces)
        draft.name = short.isEmpty ? String(localized: "Note") : short
        return draft
    }
}
