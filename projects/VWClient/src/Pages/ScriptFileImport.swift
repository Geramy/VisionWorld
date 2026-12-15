import Foundation
import UniformTypeIdentifiers

enum ScriptFileImportError: Error, LocalizedError, Equatable {
    case empty
    case tooLarge(limit: Int)
    case unreadable
    case invalidUtf8

    var errorDescription: String? {
        switch self {
        case .empty:
            return "That script file is empty."
        case .tooLarge(let limit):
            return "Script file is larger than the \(limit / 1024) kB limit."
        case .unreadable:
            return "Could not read the chosen script file."
        case .invalidUtf8:
            return "Script file must be plain UTF-8 text."
        }
    }
}

/// Reads a `.luau`, `.lua`, or plain-text script file chosen from Files / Finder.
enum ScriptFileImport {
    /// Matches `vw::things::kMaxScriptBytes` on the server.
    static let maxBytes = 32 * 1024

    static var allowedTypes: [UTType] {
        var types: [UTType] = [
            UTType(importedAs: "com.visionworld.luau"),
            .plainText,
            .sourceCode,
            .text,
        ]
        for ext in ["luau", "lua"] {
            if let type = UTType(filenameExtension: ext), !types.contains(type) {
                types.append(type)
            }
        }
        return types
    }

    static func decode(_ data: Data) throws -> String {
        if data.isEmpty {
            throw ScriptFileImportError.empty
        }
        if data.count > maxBytes {
            throw ScriptFileImportError.tooLarge(limit: maxBytes)
        }
        if data.contains(0) {
            throw ScriptFileImportError.invalidUtf8
        }
        guard var text = String(data: data, encoding: .utf8) else {
            throw ScriptFileImportError.invalidUtf8
        }
        if text.hasPrefix("\u{FEFF}") {
            text.removeFirst()
        }
        text = text.replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")
        if text.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty {
            throw ScriptFileImportError.empty
        }
        return text
    }

    static func load(url: URL) throws -> String {
        let scoped = url.startAccessingSecurityScopedResource()
        defer {
            if scoped {
                url.stopAccessingSecurityScopedResource()
            }
        }
        let data: Data
        do {
            let handle = try FileHandle(forReadingFrom: url)
            defer { try? handle.close() }
            data = try handle.read(upToCount: maxBytes + 1) ?? Data()
        } catch {
            throw ScriptFileImportError.unreadable
        }
        return try decode(data)
    }
}
