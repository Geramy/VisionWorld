vw_add_schemas(VWSchemas
    common/Space.fbs
    movement/Avatars.fbs
    movement/Move.fbs
    session/Hello.fbs
    session/PlayerJoined.fbs
    session/PlayerLeft.fbs
    session/Welcome.fbs
    transport/UdpTicket.fbs
)
add_library(VW::Schemas ALIAS VWSchemas)
