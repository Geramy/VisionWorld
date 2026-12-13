import SwiftUI
import UniformTypeIdentifiers

/// The files that can be brought into the world. Info.plist names them too, so that the Files
/// app offers this app for them.
enum ImportTypes {
    static let all = [UTType(importedAs: "org.khronos.glb")]
}

extension View {
    /// The system's own file chooser. `chosen` opens the page that shows the file.
    func choosesFile(_ isChoosing: Binding<Bool>, for importing: VWImport, chosen: @escaping () -> Void) -> some View {
        fileImporter(isPresented: isChoosing, allowedContentTypes: ImportTypes.all) { result in
            guard case .success(let file) = result else { return }
            importing.open(file)
            // This page is opened here, so nobody else needs to.
            _ = importing.takeNews()
            chosen()
        }
    }
}
