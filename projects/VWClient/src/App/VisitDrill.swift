import SwiftUI

/// Enters and leaves by itself, for tests. "-DrillVisits 10" goes in ten times and
/// stays for "-DrillSeconds 4" each time. "-DrillEnding system" closes the world as
/// the system does, instead of leaving.
@MainActor
final class VisitDrill {
    private let visits = UserDefaults.standard.integer(forKey: "DrillVisits")
    private let seconds = max(UserDefaults.standard.double(forKey: "DrillSeconds"), 2)
    private let isEndedBySystem = UserDefaults.standard.string(forKey: "DrillEnding") == "system"

    /// "-DrillMenu settings" also opens the menu at that page, or at "home".
    private let page = UserDefaults.standard.string(forKey: "DrillMenu")

    func run(_ entrance: Entrance, leave: DismissImmersiveSpaceAction) async {
        for visit in stride(from: 1, through: visits, by: 1) {
            await wait { entrance.stage == .outside && entrance.windows.hasWindow }
            VWClientEngine.log("Drill: visit \(visit) of \(visits)")
            entrance.enterByItself()
            await wait { entrance.stage == .inside && !entrance.windows.hasWindow }
            try? await Task.sleep(for: .seconds(seconds))
            if let page {
                await openMenu(entrance, at: page)
            }
            if isEndedBySystem {
                closeWorldAsTheSystemDoes()
            } else {
                await entrance.leave(leave)
            }
        }
        if visits > 0 {
            await wait { entrance.stage == .outside && entrance.windows.hasWindow }
            VWClientEngine.log("Drill: done, the window is back")
        }
    }

    private func openMenu(_ entrance: Entrance, at page: String) async {
        entrance.toggleMenu()
        await wait { entrance.windows.hasWindow }
        entrance.menu.pages = [page]
        try? await Task.sleep(for: .seconds(seconds))
    }

    private func wait(until isTrue: () -> Bool) async {
        while !isTrue() {
            try? await Task.sleep(for: .milliseconds(100))
        }
    }

    private func closeWorldAsTheSystemDoes() {
        let worlds = UIApplication.shared.openSessions.filter { $0.role != .windowApplication }
        VWClientEngine.log("Drill: the system closes \(worlds.count) world")
        for world in worlds {
            UIApplication.shared.requestSceneSessionDestruction(world, options: nil)
        }
    }
}
