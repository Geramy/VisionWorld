import Observation

/// What the phone is for now, for the pages to show.
@MainActor
@Observable
final class ModeModel {
    private(set) var mode = VWPhoneMode.looking
    private(set) var offersToPair = false
    private(set) var explainsPermission = false

    let link = VWMyGlasses()
    let text: GlassesText
    private(set) var glasses: VWMyGlassesNews

    private let keeper = VWModeKeeper()

    init() {
        glasses = link.news
        text = GlassesText(link.field)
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

    /// Nothing changes by itself while the person is busy.
    func hold(_ isBusy: Bool) {
        keeper.hold(isBusy)
        refresh()
    }

    func play() {
        keeper.play()
        refresh()
    }

    func decline() {
        keeper.decline()
        refresh()
    }

    private func refresh() {
        if mode != keeper.mode { mode = keeper.mode }
        if offersToPair != keeper.offersToPair { offersToPair = keeper.offersToPair }
        if explainsPermission != keeper.explainsPermission {
            explainsPermission = keeper.explainsPermission
        }
    }
}
