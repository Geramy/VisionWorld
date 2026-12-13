import Foundation

/// What the page Graphics says about each kind. The steps come from GraphicsChoice, and what
/// they cost was measured with "vw_frame_times -Steps YES"; see docs/Drawing.md.
struct GraphicsWords: Identifiable {
    let kind: VWGraphicsKind
    let title: LocalizedStringResource
    /// A name for each step, the plainest first.
    let steps: [LocalizedStringResource]
    let costs: LocalizedStringResource

    var id: Int { kind.rawValue }

    static let all: [GraphicsWords] = [
        GraphicsWords(
            kind: .people, title: "People", steps: ["Soft", "Normal", "Fine"],
            costs: "How finely skin, hair and cloth are painted. Fine takes more memory, and you see it at arm's length. A change takes a few seconds."),
        GraphicsWords(
            kind: .ground, title: "Ground", steps: ["Soft", "Normal", "Sharp"],
            costs: "How clearly you see grass, sand and stone. Soft saves about 35 MB of memory. Sharp takes a little more time for each picture."),
        GraphicsWords(
            kind: .distance, title: "Details far away", steps: ["Near", "Normal", "Far"],
            costs: "From how far away people and hills still show all their shape. Far takes up to a third more time for each picture."),
        GraphicsWords(
            kind: .water, title: "Water", steps: ["Smooth", "Normal", "Fine ripples"],
            costs: "Ripples, and clouds that mirror in them. It costs little."),
        GraphicsWords(
            kind: .sky, title: "Sky and clouds", steps: ["Soft", "Normal"],
            costs: "Soft clouds save about 20 MB of memory."),
        GraphicsWords(
            kind: .shadows, title: "Shadows on the ground", steps: ["Off", "On"],
            costs: "Under people and things. They cost little."),
    ]
}
