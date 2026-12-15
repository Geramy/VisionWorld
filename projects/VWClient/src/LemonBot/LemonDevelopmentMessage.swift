#if VW_DEVELOPMENT
import Foundation

/// A local message left by the paired development Mac. This reader never writes the message.
struct LemonDevelopmentMessage {
    private let file: URL?
    private var latest: String?
    private var dismissed: String?
    private var nextRead: ContinuousClock.Instant = .now
    private let interval: Duration

    init(directory: URL?, interval: Duration = .zero) {
        self.interval = interval
        file = directory?.appending(path: "message.txt")
        if var directory {
            try? FileManager.default.createDirectory(at: directory, withIntermediateDirectories: true,
                                                     attributes: [.posixPermissions: 0o700])
            var local = URLResourceValues()
            local.isExcludedFromBackup = true
            try? directory.setResourceValues(local)
        }
    }

    mutating func update(ownBot: Bool, dismiss: Bool, now: ContinuousClock.Instant = .now) -> String? {
        guard ownBot else { return nil }
        if dismiss { dismissed = latest }
        if now >= nextRead {
            nextRead = now + interval
            latest = read()
            if latest != dismissed { dismissed = nil }
        }
        return latest == dismissed ? nil : latest
    }

    private func read() -> String? {
        guard let file,
              let values = try? file.resourceValues(forKeys: [.isRegularFileKey, .isSymbolicLinkKey, .fileSizeKey]),
              values.isRegularFile == true, values.isSymbolicLink != true,
              let size = values.fileSize, size > 0, size <= 1024,
              let reader = try? FileHandle(forReadingFrom: file) else { return nil }
        defer { try? reader.close() }
        guard let bytes = try? reader.read(upToCount: 1025), bytes.count <= 1024,
              let text = String(data: bytes, encoding: .utf8) else { return nil }
        let clean = text.trimmingCharacters(in: .whitespacesAndNewlines)
        return clean.isEmpty ? nil : clean
    }
}
#endif
