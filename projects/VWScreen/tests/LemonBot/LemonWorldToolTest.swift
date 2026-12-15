import Foundation

@main
enum LemonWorldToolTest {
    static func main() {
        precondition(LemonWorldTool.parse(name: "world_location", arguments: "{}") == .location)
        precondition(LemonWorldTool.expectedWorldTool("What is the idea behind that name?") == nil)
        precondition(LemonWorldTool.expectedWorldTool("I am facing a challenge") == nil)
        precondition(LemonWorldTool.expectedWorldTool("How many other players are close to me?") == .nearbyPlayers)
        for question in ["How many players are near me?", "Who is here?", "How many players are there?",
                         "Who else is here?", "Anyone near me?", "Are there any players nearby?"] {
            precondition(LemonWorldTool.expectedWorldTool(question) == .nearbyPlayers)
        }
        precondition(LemonWorldTool.expectedWorldTool("What does ‘who is here’ mean?") == nil)
        precondition(LemonWorldTool.expectedWorldTool("How many players are there in chess?") == nil)
        precondition(LemonWorldTool.expectedWorldTool("What time is it in this world?") == .time)
        precondition(LemonWorldTool.expectedWorldTool("Which way am I facing?") == .location)
        precondition(LemonWorldTool.expectedWorldTool("Who owns that building?") == .selectedObject)
        precondition(LemonWorldTool.expectedWorldTool("Who owns that building's land?") == .land)
        let scene = ["selected": "The object owner is unknown.", "land": "This land is closed to you."]
        precondition(LemonWorldTool.selectedObject.facts(scene: scene, inventoryCount: { nil }) == scene["selected"])
        precondition(LemonWorldTool.land.facts(scene: scene, inventoryCount: { nil }) == scene["land"])
        for question in ["What do you see?", "What can you see right now?", "Describe my surroundings", "What is next to me?"] {
            precondition(LemonWorldTool.expectedWorldTool(question) == .surroundings)
        }
        for question in ["How many people can you see?", "Are there players next to me?"] {
            precondition(LemonWorldTool.expectedWorldTool(question) == .nearbyPlayers)
        }
        precondition(LemonWorldTool.expectedWorldTool("Can you see why this name fits?") == nil)
        precondition(LemonWorldTool.expectedWorldTool("What can you tell me?") == nil)
        let sceneTurns: [(String, LemonWorldTool.SceneReply?)] = [
            ("What do you see?", .overview),
            ("What can you tell me?", .orientation),
            ("How many players can you see?", .players),
            ("Any people next to me?", .players),
            ("Suggest a name for my treehouse", nil),
            ("What can you tell me?", nil)
        ]
        var messages = [[String: String]]()
        for (question, tool) in sceneTurns {
            messages.append(["role": "user", "content": question])
            precondition(LemonWorldTool.sceneReply(for: messages) == tool)
            messages.append(["role": "assistant", "content": "Example answer"])
        }
        precondition(LemonWorldTool.asksAboutVisibility("How many people can you see?"))
        precondition(!LemonWorldTool.asksAboutVisibility("Who is nearby?"))
        precondition(LemonWorldTool.placeQuery("Find Lantern Shore") == "Lantern Shore")
        precondition(LemonWorldTool.placeQuery("Can you find beacon's sure?") == "beacon's sure")
        precondition(LemonWorldTool.placeQuery("Find lantern shore.") == "lantern shore")
        precondition(LemonWorldTool.expectedWorldTool("What time is it in the game?") == .time)
        precondition(LemonWorldTool.placeQuery("Directions to harbor lantern?") == "harbor lantern")
        precondition(LemonWorldTool.placeQuery("Give me directions to elm?") == "elm")
        precondition(LemonWorldTool.placeQuery("How do I get to elm?") == "elm")
        precondition(LemonWorldTool.placeQuery("Find a rhyme for shore") == nil)
        precondition(LemonWorldTool.placeQuery("Show me how to build") == nil)
        precondition(LemonWorldTool.worldSpeech("In this game, you are facing north.") == "In this world, you are facing north.")
        precondition(!LemonWorldTool.inventory.isRequested(by: "Tell me a joke", expected: nil))
        precondition(!LemonWorldTool.placeSearch("Elsewhere").isRequested(by: "Where is Harbor Square?", expected: .placeSearch("")))
        precondition(LemonWorldTool.placeSearch("Harbor Square").isRequested(by: "Where is Harbor Square?", expected: .placeSearch("")))
        precondition(!LemonWorldTool.placeSearch("Harbor").isRequested(by: "Where is Shallowharbor?", expected: .placeSearch("")))
        precondition(LemonWorldTool.parse(name: "world_location", arguments: "{\"id\":2}") == nil)
        precondition(LemonWorldTool.parse(name: "change_world", arguments: "{}") == nil)
        precondition(LemonWorldTool.parse(name: "world_place_search", arguments: "{\"query\":\"Harbor\"}") == .placeSearch("Harbor"))
        precondition(LemonWorldTool.parse(name: "world_place_search", arguments: "{\"query\":7}") == nil)
        precondition(LemonWorldTool.parse(name: "world_place_search", arguments: "{\"query\":\" \"}") == nil)
    }
}
