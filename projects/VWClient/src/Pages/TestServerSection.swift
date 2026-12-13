import SwiftUI

/// Where testers type the address of their own server. See TestServer.
struct TestServerSection: View {
    @Environment(Entrance.self) private var entrance
    @AppStorage("TestServer") private var saved = ""
    @State private var typed = ""
    @State private var person = VWTestServerField.person
    @FocusState private var isTyping: Bool

    private var isFine: Bool { typed.isEmpty || VWTestServerField.takes(typed) }

    var body: some View {
        Section {
            TextField("Address, such as 192.168.1.20", text: $typed)
                .autocorrectionDisabled()
                #if !os(macOS)
                .textInputAutocapitalization(.never)
                .keyboardType(.numbersAndPunctuation)
                #endif
                .submitLabel(.done)
                .focused($isTyping)
            if let person {
                LabeledContent("Who you are there", value: person)
                Button("Be somebody else", role: .destructive) {
                    VWTestServerField.forgetPerson()
                    self.person = nil
                }
            }
        } header: {
            Text("Test server")
        } footer: {
            VStack(alignment: .leading, spacing: 8) {
                if !isFine, !isTyping {
                    Text("This address is not used. It has to be the number of a computer in your own network, not a name and not a place on the internet, because the connection is not encrypted.")
                        .foregroundStyle(.red)
                }
                Text("Only for testers who run a server themselves. The name that you first enter with is who you are there. Choose one that no other tester uses: two with the same name are one person, with the same friends and land. Leave the address empty to explore on your own.")
            }
        }
        .onAppear { typed = saved }
        .onChange(of: typed) {
            let chosen = isFine ? typed : ""
            guard chosen != saved else { return }
            saved = chosen
            entrance.findServerAgain()
        }
    }
}
