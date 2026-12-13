import Foundation

/// Uses the inventory by itself, for tests. "-DrillInventory list" makes a few things.
/// "note", "rights", "choose", "carry", "rename" and "delete" also go on to that step.
@MainActor
struct InventoryDrill {
    private let step = UserDefaults.standard.string(forKey: "DrillInventory")

    func run(_ model: InventoryModel) async {
        guard let step else { return }
        await wait { model.view?.isComplete == true }
        model.open(0)
        await wait { model.view?.isComplete == true && model.view?.path.isEmpty == true }
        model.makeFolder("House by the lake")
        model.makeFolder("Garden 10")
        model.makeFolder("Garden 9")
        model.keepPlace("Where I began")
        _ = await model.keep(
            NoteDraft(number: nil, folder: 0, name: "Shopping", text: "Bread\nTwo chairs\nA lamp"))
        await wait { (model.view?.entries.count ?? 0) >= 13 }
        guard let note = model.view?.entries.first(where: { $0.kind == .note }) else { return }
        switch step {
        case "note": model.choose(.open, for: [note])
        case "rights": model.choose(.rights, for: [note])
        case "rename": model.choose(.rename, for: [note])
        case "carry": model.choose(.move, for: [note])
        case "delete": model.question = .emptyTrash
        case "choose":
            model.chosen = Set(model.view?.entries.filter { !$0.isHome }.prefix(2).map(\.number) ?? [])
        default: break
        }
        VWWorldEngine.log("Drill: the inventory has \(model.view?.entries.count ?? 0) entries")
    }

    private func wait(until isTrue: () -> Bool) async {
        while !Task.isCancelled && !isTrue() {
            try? await Task.sleep(for: .milliseconds(50))
        }
    }
}
