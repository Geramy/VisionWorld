import SwiftUI

/// Something the app could do now, if the person wants it.
struct OfferCard: View {
    let model: ModeModel

    var body: some View {
        VStack(spacing: 12) {
            Text(question).font(.headline)
            HStack(spacing: 12) {
                Button("Not now", action: model.decline).buttonStyle(.glass)
                Button(answer, action: model.accept).buttonStyle(.glassProminent)
            }
        }
        .padding(16)
        .frame(maxWidth: .infinity)
        .background(.black.opacity(0.3), in: .rect(cornerRadius: 20))
    }

    private var question: LocalizedStringKey {
        switch model.offer {
        case .continueOnGlasses: "Continue on your glasses?"
        case .continueOnPhone: "Your glasses are gone. Go on here?"
        default: "Glasses are nearby"
        }
    }

    private var answer: LocalizedStringKey {
        switch model.offer {
        case .continueOnGlasses: "Continue there"
        case .continueOnPhone: "Go on here"
        default: "Pair with your glasses"
        }
    }
}
