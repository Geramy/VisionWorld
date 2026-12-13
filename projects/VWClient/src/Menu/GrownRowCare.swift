import SwiftUI

/// Trial: opens and closes the volume in which the system shows the row of buttons.
@MainActor
final class GrownRowCare {
    static let group = "GrownRow"
    /// The system gives no more than two metres, and no more below the eyes for a higher one.
    static let metres = Size3D(width: 2, height: 1, depth: 2)

    private struct Actions {
        let open: OpenWindowAction
        let close: DismissWindowAction
    }

    let row: VWGrownRow
    private var actions: Actions?
    private var shown: Set<UUID> = []

    init(row: VWGrownRow) {
        self.row = row
    }

    /// Any window can hand these over. They keep working after it has closed.
    func use(open: OpenWindowAction, close: DismissWindowAction) {
        actions = Actions(open: open, close: close)
    }

    func volume(_ id: UUID, isShown: Bool) {
        if isShown {
            shown.insert(id)
        } else {
            shown.remove(id)
        }
    }

    /// Call it a few times a second.
    func tend(isInWorld: Bool) {
        guard let actions, UIApplication.shared.applicationState == .active else { return }
        switch row.next(
            inWorld: isInWorld, hasVolume: !shown.isEmpty, now: ProcessInfo.processInfo.systemUptime)
        {
        case .open: actions.open(id: Self.group)
        case .close: actions.close(id: Self.group)
        default: break
        }
    }
}
