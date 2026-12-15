import Foundation

enum LemonTranscriptionMode: String {
    case onThisDevice, lemonadeWhisper

    static let key = "LemonTranscriptionMode"

    static var defaultMode: Self {
        #if os(visionOS)
        .onThisDevice
        #else
        .lemonadeWhisper
        #endif
    }

    static var selected: Self {
        #if os(visionOS)
        if let choice = UserDefaults.standard.string(forKey: key).flatMap(Self.init(rawValue:)) {
            return choice
        }
        #endif
        return defaultMode
    }

    @MainActor
    func transcribe(_ recording: Data, local: (Data) async throws -> String,
                    remote: (Data) async throws -> String) async throws -> String {
        try Task.checkCancellation()
        switch self {
        case .onThisDevice: return try await local(recording)
        case .lemonadeWhisper: return try await remote(recording)
        }
    }
}
