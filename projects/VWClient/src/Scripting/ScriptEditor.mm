#include <VWClient/Scripting/ScriptEditorBridge.hpp>

#include <VWClient/App/AppText.hpp>
#include <VWClient/App/Visit.hpp>

#include <string>
#include <utility>
#include <vector>

@interface VWScriptDiagnostic ()
- (instancetype)initWithWire:(const vw::things::ScriptDiagnosticWire&)wire;
@end

@implementation VWScriptDiagnostic

- (instancetype)initWithWire:(const vw::things::ScriptDiagnosticWire&)wire {
    if (self = [super init]) {
        _isError = wire.is_error;
        _code = vw::client::app_text(wire.code);
        _line = wire.line;
        _column = wire.column;
        _message = vw::client::app_text(wire.message);
    }
    return self;
}

@end

@implementation VWScriptEditor {
    std::shared_ptr<vw::client::ScriptLink> _link;
    std::shared_ptr<const vw::client::ScriptLink::View> _view;
}

- (instancetype)initWithLink:(std::shared_ptr<vw::client::ScriptLink>)link {
    if (self = [super init]) {
        _link = std::move(link);
        _view = _link ? _link->view() : std::make_shared<const vw::client::ScriptLink::View>();
    }
    return self;
}

- (uint64_t)thingId { return static_cast<uint64_t>(_view->thing); }
- (uint64_t)revision { return _view->revision; }
- (BOOL)isKnown { return _view->state.has_value(); }
- (BOOL)canEdit { return _view->state && _view->state->can_edit; }
- (BOOL)isRunning { return _view->state && _view->state->is_running; }
- (BOOL)canUndo { return _view->state && _view->state->can_undo; }
- (NSString*)source { return _view->state ? vw::client::app_text(_view->state->source) : @""; }
- (NSUInteger)memoryBytes { return _view->state ? _view->state->memory_bytes : 0; }
- (VWScriptAiStatus)aiStatus {
    return _view->state ? static_cast<VWScriptAiStatus>(_view->state->ai_status) : VWScriptAiStatusIdle;
}
- (NSString*)aiReply { return _view->state ? vw::client::app_text(_view->state->ai_reply) : @""; }
- (NSString*)aiProposedSource {
    return _view->state ? vw::client::app_text(_view->state->ai_proposed_source) : @"";
}
- (NSString*)notice { return _view->state ? vw::client::app_text(_view->state->notice) : @""; }

- (NSArray<VWScriptDiagnostic*>*)diagnostics {
    if (!_view->state) { return @[]; }
    NSMutableArray<VWScriptDiagnostic*>* out =
        [NSMutableArray arrayWithCapacity:_view->state->diagnostics.size()];
    for (const auto& d : _view->state->diagnostics) {
        [out addObject:[[VWScriptDiagnostic alloc] initWithWire:d]];
    }
    return out;
}

- (NSArray<NSString*>*)consoleLines {
    if (!_view->state) { return @[]; }
    NSMutableArray<NSString*>* out =
        [NSMutableArray arrayWithCapacity:_view->state->console.size()];
    for (const auto& line : _view->state->console) {
        [out addObject:vw::client::app_text(line)];
    }
    return out;
}

- (void)reload {
    if (!_link) { return; }
    _link->send({.thing = _view->thing, .action = vw::things::ScriptAction::Load});
}

- (void)check:(NSString*)source {
    if (!_link) { return; }
    _link->send({.thing = _view->thing,
                 .action = vw::things::ScriptAction::Check,
                 .source = vw::client::text_from(source)});
}

- (void)saveAndRun:(NSString*)source {
    if (!_link) { return; }
    _link->send({.thing = _view->thing,
                 .action = vw::things::ScriptAction::SaveAndRun,
                 .source = vw::client::text_from(source)});
}

- (void)stop {
    if (!_link) { return; }
    _link->send({.thing = _view->thing, .action = vw::things::ScriptAction::Stop});
}

- (void)undo {
    if (!_link) { return; }
    _link->send({.thing = _view->thing, .action = vw::things::ScriptAction::Undo});
}

- (void)askAi:(NSString*)prompt
       source:(NSString*)source
      history:(NSArray<NSString*>*)history {
    if (!_link) { return; }
    std::vector<std::string> turns;
    turns.reserve(history.count);
    for (NSString* entry in history) {
        turns.push_back(vw::client::text_from(entry));
    }
    _link->send({.thing = _view->thing,
                 .action = vw::things::ScriptAction::AskAi,
                 .source = vw::client::text_from(source),
                 .prompt = vw::client::text_from(prompt),
                 .history = std::move(turns)});
}

@end

@implementation VWWorldEngine (Scripting)

- (VWScriptEditor*)scriptEditor {
    return [[VWScriptEditor alloc] initWithLink:[self visit]->scripts];
}

@end
