import Observation
import SwiftUI

/// What the inventory page shows, and what the player does there.
@MainActor @Observable
final class InventoryModel {
    /// Entries on their way to another folder.
    struct Carried {
        let entries: [VWEntry]
        let isCopy: Bool
    }

    /// What the player is about to give to a friend.
    struct Giving: Identifiable {
        let entries: [VWEntry]
        var id: VWEntryNumber { entries.first?.number ?? 0 }
        /// Whether all of it may be copied. The contents of folders are for the server to see.
        var isCopy: Bool { entries.allSatisfy { $0.kind == .folder || $0.allowed.contains(.copy) } }
        var hasFolders: Bool { entries.contains { $0.kind == .folder } }
    }

    /// Something that has to be asked or typed before it happens.
    enum Question {
        case newFolder
        case place
        case rename(VWEntry)
        case remove([VWEntry])
        case emptyTrash
    }

    private(set) var view: VWInventoryView?
    private(set) var isBusy = false
    var question: Question?
    var note: NoteDraft?
    var rights: RightsDraft?
    var giving: Giving?
    var carried: Carried?
    var problem: String?
    /// Nothing unless the player is choosing several.
    var chosen: Set<VWEntryNumber>?
    var search = "" {
        didSet { if search != oldValue { look() } }
    }
    var sort = VWEntrySort(rawValue: UserDefaults.standard.integer(forKey: "InventorySort")) ?? .name {
        didSet {
            UserDefaults.standard.set(sort.rawValue, forKey: "InventorySort")
            refresh()
        }
    }

    @ObservationIgnored private let inventory: VWInventory
    /// The page opens where it was last. The server leads to the top when that is gone.
    private(set) var folder = VWEntryNumber(
        max(0, UserDefaults.standard.integer(forKey: "InventoryFolder"))) {
        didSet { UserDefaults.standard.set(Int(folder), forKey: "InventoryFolder") }
    }

    init(_ inventory: VWInventory) {
        self.inventory = inventory
    }

    /// Runs for as long as the page is there.
    func follow() async {
        look()
        while !Task.isCancelled {
            refresh()
            try? await Task.sleep(for: .milliseconds(100))
        }
        inventory.lookAway()
    }

    private func refresh() {
        guard let new = inventory.view(after: view, sort: sort) else { return }
        view = new
        // The server may have led the player elsewhere, as their folder is gone.
        if new.isConnected, !new.isSearch, new.isComplete {
            let open = new.path.last?.number ?? 0
            if folder != open { folder = open }
        }
        chosen?.formIntersection(new.entries.map(\.number))
    }

    private func look() {
        let wanted = search.trimmingCharacters(in: .whitespacesAndNewlines)
        wanted.isEmpty ? inventory.open(folder) : inventory.search(for: wanted)
    }

    func open(_ folder: VWEntryNumber) {
        self.folder = folder
        chosen = nil
        if search.isEmpty { look() } else { search = "" }
    }

    /// What a tap on an entry does. NO when it has nothing to show.
    func tap(_ entry: VWEntry) -> Bool {
        if chosen != nil {
            if !entry.isHome {
                chosen?.formSymmetricDifference([entry.number])
            }
            return true
        }
        guard entry.can(.open) else { return false }
        choose(.open, for: [entry])
        return true
    }

    /// The one place where an option of an entry leads to what it does.
    func choose(_ option: VWEntryOption, for entries: [VWEntry]) {
        guard let first = entries.first else { return }
        let numbers = entries.map { NSNumber(value: $0.number) }
        switch option {
        case .open:
            first.kind == .folder ? open(first.number) : edit(first)
        case .goThere:
            use(first) { $0.go(to: $1) }
        case .placeIt:
            use(first) { $0.place($1) }
        case .rename:
            question = .rename(first)
        case .move:
            carried = Carried(entries: entries, isCopy: false)
        case .copy:
            carried = Carried(entries: entries, isCopy: true)
        case .rights:
            rights = RightsDraft(entries: entries)
        case .giveAway:
            giving = Giving(entries: entries)
        case .throwAway:
            run { $0.throwAway(numbers) }
        case .restore:
            run { $0.restore(numbers) }
        case .remove:
            question = .remove(entries)
        case .emptyTrash:
            question = .emptyTrash
        @unknown default:
            break
        }
        chosen = nil
    }

    /// The folder for something new, which cannot go into the trash.
    private var home: VWEntryNumber { view?.isInTrash == true ? 0 : folder }

    func makeFolder(_ name: String) { run { [home] in $0.makeFolder(name, in: home) } }
    func keepPlace(_ name: String) {
        // Whoever is somewhere else meant the folder for places.
        run { [home] in $0.keepPlace(named: name, in: home == 0 ? .places : home) }
    }
    func rename(_ entry: VWEntry, to name: String) { run { $0.rename(entry.number, to: name) } }
    func remove(_ entries: [VWEntry]) {
        run { $0.remove(entries.map { NSNumber(value: $0.number) }) }
    }
    func emptyTrash() { run { $0.emptyTrash() } }
    func allow(_ rights: VWEntryRights, of entries: [VWEntry]) {
        run { $0.letNextOwner(rights, of: entries.map { NSNumber(value: $0.number) }) }
    }

    func give(_ giving: Giving, to person: VWPersonNumber) {
        run { $0.give(giving.entries.map { NSNumber(value: $0.number) }, to: person) }
    }
    func answer(_ gift: VWGift, takesIt: Bool) {
        run { $0.answer(gift: gift.number, takesIt: takesIt) }
    }

    func putDown() {
        guard let carried else { return }
        let numbers = carried.entries.map { NSNumber(value: $0.number) }
        self.carried = nil
        run { [folder] in
            carried.isCopy ? $0.makeCopy(of: numbers, in: folder) : $0.move(numbers, to: folder)
        }
    }

    func writeNewNote() {
        note = NoteDraft(number: nil, folder: home == 0 ? .notes : home, name: "", text: "")
    }

    private func edit(_ entry: VWEntry) {
        Task {
            let read = await outcome { $0.read(entry.number) }
            if tell(read) {
                note = NoteDraft(
                    number: entry.number, folder: entry.number, name: entry.name, text: read.text,
                    isLocked: !entry.allowed.contains(.change) || view?.isInTrash == true)
            }
        }
    }

    /// Nothing when it is kept, or why not. The player still has the text then.
    func keep(_ note: NoteDraft) async -> String? {
        guard let number = note.number else {
            return await outcome { $0.keepNote(note.text, named: note.name, in: note.folder) }.problem
        }
        if note.text != note.oldText {
            let written = await outcome { $0.write(note.text, to: number) }
            if let problem = written.problem { return problem }
        }
        return note.name == note.oldName
            ? nil : await outcome { $0.rename(number, to: note.name) }.problem
    }

    /// Called once something happens in the world.
    @ObservationIgnored var onGoing: () -> Void = {}

    /// Reads it for something that the player wants to see in the world.
    private func use(_ entry: VWEntry, _ deed: @escaping (VWInventory, VWInventoryOutcome) -> Bool) {
        Task {
            let read = await outcome { $0.read(entry.number) }
            if tell(read), deed(inventory, read) {
                onGoing()
            }
        }
    }

    private func run(_ wish: @escaping (VWInventory) -> VWInventoryWish) {
        Task { tell(await outcome(wish)) }
    }

    /// Tells the player what went wrong. True when nothing did.
    @discardableResult
    private func tell(_ outcome: VWInventoryOutcome) -> Bool {
        problem = outcome.problem ?? problem
        return outcome.problem == nil
    }

    /// There is always one, as a wish is lost with its connection.
    private func outcome(_ wish: (VWInventory) -> VWInventoryWish) async -> VWInventoryOutcome {
        isBusy = true
        defer { isBusy = false }
        let number = wish(inventory)
        while true {
            if let outcome = inventory.takeOutcome(number) { return outcome }
            try? await Task.sleep(for: .milliseconds(50))
        }
    }
}

extension VWEntryNumber {
    /// As in HomeFolders.
    static let things: Self = 1
    static let notes: Self = 5
    static let places: Self = 6
}

extension VWEntry {
    var choices: [VWEntryOption] { options.compactMap { VWEntryOption(rawValue: $0.intValue) } }
    func can(_ option: VWEntryOption) -> Bool { choices.contains(option) }
}
