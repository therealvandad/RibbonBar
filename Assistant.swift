import Foundation
import FoundationModels

@main struct Assistant {
    static func main() async {
        guard case .available = SystemLanguageModel.default.availability else {
            print("The on-device model is unavailable. Check Apple Intelligence settings.")
            exit(2)
        }
        let input = FileHandle.standardInput.readDataToEndOfFile()
        guard let prompt = String(data: input, encoding: .utf8), !prompt.isEmpty else { exit(3) }
        do {
            let session = LanguageModelSession(instructions: "Help the user with text or questions. Respond concisely in their language. No actions are executed. Output plain text.")
            let result = try await session.respond(to: String(prompt.prefix(5000)))
            print(result.content)
        } catch {
            print("No answer was generated. Try a shorter prompt or check Apple Intelligence.")
            exit(1)
        }
    }
}
