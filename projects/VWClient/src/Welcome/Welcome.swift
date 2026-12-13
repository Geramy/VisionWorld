import SwiftUI

/// Helps someone who has just joined to get ready. Every step can be left out, and the world is
/// always one button away.
struct Welcome: View {
    /// What the window needs to show it well.
    static let size = CGSize(width: 900, height: 680)
    /// The system's grey is hard to read on the sky of a flat screen.
    #if os(visionOS)
    static let sideWords = HierarchicalShapeStyle.secondary
    #else
    static let sideWords = Color.white.opacity(0.9)
    #endif

    @Environment(Entrance.self) private var entrance
    let enter: () -> Void

    private var model: WelcomeModel { entrance.welcome }

    var body: some View {
        switch model.step {
        case .look: LookStep(finish: finish)
        case .voice: VoiceStep(finish: finish)
        case nil: EmptyView()
        }
    }

    private func finish(_ end: WelcomeEnd) {
        switch end {
        case .back:
            model.back()
        case .next:
            let isOver = model.isLast
            model.next()
            if isOver && model.leadsIn {
                entrance.engine.firstSteps.begin()
                enter()
            }
        case .enter:
            model.close()
            enter()
        case .leave:
            model.close()
        }
    }
}

/// How the player leaves a step.
enum WelcomeEnd { case back, next, enter, leave }

/// The line with the buttons below every step.
struct WelcomeButtons: View {
    @Environment(Entrance.self) private var entrance
    let finish: (WelcomeEnd) -> Void

    private var model: WelcomeModel { entrance.welcome }

    var body: some View {
        HStack(spacing: 16) {
            if model.leadsIn, !model.isLast {
                Button { finish(.enter) } label: { label("Go straight in") }
            }
            Spacer(minLength: 0)
            if !model.isFirst {
                Button { finish(.back) } label: { label("Back") }
            }
            Button { finish(.next) } label: {
                label(!model.leadsIn ? "Done" : model.isLast ? "Enter the world" : "Next")
            }
            #if os(visionOS)
            .buttonStyle(.borderedProminent)
            #else
            .buttonStyle(.homeMain)
            #endif
            .keyboardShortcut(.defaultAction)
        }
        #if os(visionOS)
        .buttonStyle(.bordered)
        #else
        .buttonStyle(.homeSide)
        #endif
        .controlSize(.large)
    }

    /// All of the same size, so that leaving the welcome out is as easy as going on.
    private func label(_ words: LocalizedStringKey) -> some View {
        #if os(visionOS)
        Text(words).frame(minWidth: 120)
        #else
        Text(words).lineLimit(1).minimumScaleFactor(0.7)
        #endif
    }
}
