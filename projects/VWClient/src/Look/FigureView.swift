import SwiftUI

/// The player's figure in a window, for someone who is not in the world yet. Dragging turns it.
struct FigureView: View {
    /// In radians for each point.
    private static let gain: Float = .pi / 400

    let editor: VWAvatarEditor
    let showsFace: Bool

    @State private var last: CGFloat = 0

    var body: some View {
        FigureSurface(editor: editor, showsFace: showsFace)
            .contentShape(.rect)
            .gesture(
                DragGesture(minimumDistance: 2)
                    .onChanged { drag in
                        editor.turn(by: Float(drag.translation.width - last) * Self.gain)
                        last = drag.translation.width
                    }
                    .onEnded { _ in last = 0 })
            .accessibilityElement()
            .accessibilityLabel("Your figure")
            .accessibilityAdjustableAction { editor.turn(by: $0 == .increment ? .pi / 4 : -.pi / 4) }
    }
}

#if os(macOS)
private struct FigureSurface: NSViewRepresentable {
    let editor: VWAvatarEditor
    let showsFace: Bool

    func makeNSView(context: Context) -> FigureLayerView { FigureLayerView(editor: editor) }
    func updateNSView(_ view: FigureLayerView, context: Context) { view.showsFace = showsFace }
    static func dismantleNSView(_ view: FigureLayerView, coordinator: ()) { view.close() }
}

private final class FigureLayerView: NSView {
    private let editor: VWAvatarEditor
    private let metal = CAMetalLayer()
    private var display: VWFigureDisplay?
    var showsFace = false { didSet { display?.showsFace = showsFace } }

    init(editor: VWAvatarEditor) {
        self.editor = editor
        super.init(frame: .zero)
        wantsLayer = true
        layer = metal
    }

    required init?(coder: NSCoder) { nil }

    override func layout() {
        super.layout()
        fit()
    }

    override func viewDidChangeBackingProperties() {
        super.viewDidChangeBackingProperties()
        fit()
    }

    func close() {
        display?.finish()
        display = nil
    }

    private func fit() {
        guard let window, bounds.width > 0, bounds.height > 0 else { return }
        metal.contentsScale = window.backingScaleFactor
        metal.drawableSize = convertToBacking(bounds).size
        if display == nil {
            display = editor.display(in: metal)
            display?.showsFace = showsFace
        }
    }
}
#else
private struct FigureSurface: UIViewRepresentable {
    let editor: VWAvatarEditor
    let showsFace: Bool

    func makeUIView(context: Context) -> FigureLayerView { FigureLayerView(editor: editor) }
    func updateUIView(_ view: FigureLayerView, context: Context) { view.showsFace = showsFace }
    static func dismantleUIView(_ view: FigureLayerView, coordinator: ()) { view.close() }
}

private final class FigureLayerView: UIView {
    private let editor: VWAvatarEditor
    private var display: VWFigureDisplay?
    var showsFace = false { didSet { display?.showsFace = showsFace } }

    override class var layerClass: AnyClass { CAMetalLayer.self }
    private var metal: CAMetalLayer { layer as! CAMetalLayer }

    init(editor: VWAvatarEditor) {
        self.editor = editor
        super.init(frame: .zero)
    }

    required init?(coder: NSCoder) { nil }

    override func layoutSubviews() {
        super.layoutSubviews()
        guard bounds.width > 0, bounds.height > 0 else { return }
        let scale = max(traitCollection.displayScale, 2)
        metal.contentsScale = scale
        metal.drawableSize = CGSize(width: bounds.width * scale, height: bounds.height * scale)
        if display == nil {
            display = editor.display(in: metal)
            display?.showsFace = showsFace
        }
    }

    func close() {
        display?.finish()
        display = nil
    }
}
#endif
