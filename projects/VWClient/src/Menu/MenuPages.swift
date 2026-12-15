/// All pages, in the order in which the menu lists them. To add one, write its file
/// in Pages and name it here.
@MainActor
enum MenuPages {
    #if os(visionOS)
    private static let ofTheDevice: [MenuPage] = [.phone]
    #else
    private static let ofTheDevice: [MenuPage] = []
    #endif

    static let all: [MenuPage] = [
        .avatar,
        .people,
        .friends,
        .chat,
        .lemonConversation,
        .inventory,
        .build,
        .importing,
        .waypoints,
        .settings,
        .intelligence,
        .graphics,
        .moving,
        .about,
        .notices,
        .claim,
        .rename,
        .rights,
        .edit,
        .script,
    ] + ofTheDevice

    static var listed: [MenuPage] { all.filter(\.isListed) }

    static var atTheEntrance: [MenuPage] { listed.filter { !$0.isOnlyInWorld } }

    static func page(_ id: String) -> MenuPage? { all.first { $0.id == id } }
}
