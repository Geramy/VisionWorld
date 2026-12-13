import Foundation

/// The command line of vw_make_scan. Nothing when it cannot be understood.
struct Options {
    var photos: URL
    var model: URL
    var height: Float = 0
    var surroundings = false
    var keep: URL?

    init?(_ arguments: [String]) {
        var names: [String] = []
        var rest = arguments[...]
        while let word = rest.popFirst() {
            switch word {
            case "--height":
                guard let metres = rest.popFirst().flatMap(Float.init), metres > 0, metres < 100 else { return nil }
                height = metres
            case "--surroundings": surroundings = true
            case "--keep":
                guard let folder = rest.popFirst() else { return nil }
                keep = URL(filePath: folder)
            default:
                if word.hasPrefix("-") { return nil }
                names.append(word)
            }
        }
        guard names.count == 2, names[1].hasSuffix(".glb") else { return nil }
        photos = URL(filePath: names[0])
        model = URL(filePath: names[1])
    }
}
