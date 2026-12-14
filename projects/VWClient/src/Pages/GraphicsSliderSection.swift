import SwiftUI

/// Chooses how finely one kind of thing is drawn, in a few steps.
struct GraphicsSliderSection: View {
    private let words: GraphicsWords
    private let finest: Int
    @AppStorage private var step: Int

    init(words: GraphicsWords) {
        self.words = words
        finest = VWGraphics.finestStep(of: words.kind)
        _step = AppStorage(wrappedValue: VWGraphics.usualStep(of: words.kind), VWGraphics.setting(of: words.kind))
    }

    /// A launch argument may ask for more than there is.
    private var now: LocalizedStringResource { words.steps[min(max(step, 0), finest)] }

    var body: some View {
        Section {
            HStack {
                Text(words.title)
                Spacer()
                Text(now).foregroundStyle(.secondary)
            }
            .accessibilityHidden(true)
            Slider(
                value: Binding { Double(min(step, finest)) } set: { step = Int($0.rounded()) },
                in: 0...Double(finest), step: 1
            ) {
                Text(words.title)
            }
            .labelsHidden()
            .accessibilityValue(Text(now))
            .controllerMenuAction(
                VWGraphics.setting(of: words.kind), adjust: { step = min(max(step + $0, 0), finest) }
            ) {}
        } footer: {
            Text(words.costs)
        }
    }
}
