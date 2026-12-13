import Observation

/// What the phone is for now, for the pages to show.
@MainActor
@Observable
final class ModeModel {
    private(set) var mode = VWPhoneMode.looking
    private(set) var offer = VWPhoneOffer.none
    private(set) var explainsPermission = false

    let link = VWMyGlasses()
    private(set) var glasses: VWMyGlassesNews

    private let keeper = VWModeKeeper()

    init() {
        glasses = link.news
    }

    /// Runs as long as a page shows it.
    func follow() async {
        while !Task.isCancelled {
            glasses = link.news
            keeper.see(glasses)
            keeper.advance()
            refresh()
            try? await Task.sleep(for: .milliseconds(250))
        }
    }

    func choose(_ mode: VWPhoneMode) {
        keeper.choose(mode)
        refresh()
    }

    func accept() {
        keeper.accept()
        refresh()
    }

    func decline() {
        keeper.decline()
        refresh()
    }

    private func refresh() {
        if mode != keeper.mode { mode = keeper.mode }
        if offer != keeper.offer { offer = keeper.offer }
        if explainsPermission != keeper.explainsPermission {
            explainsPermission = keeper.explainsPermission
        }
    }
}
