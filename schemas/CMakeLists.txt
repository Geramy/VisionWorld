vw_add_schemas(VWSchemas
    common/Space.fbs
    movement/Avatars.fbs
    movement/Move.fbs
    movement/Travel.fbs
    nexus/WorldCode.fbs
    session/Hello.fbs
    session/PersonProof.fbs
    session/PlayerJoined.fbs
    session/PlayerLeft.fbs
    session/Welcome.fbs
    terrain/LandOverview.fbs
    terrain/TerrainChunk.fbs
    transport/UdpTicket.fbs
    weather/CloudWeather.fbs
)
add_library(VW::Schemas ALIAS VWSchemas)
