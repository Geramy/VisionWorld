vw_add_schemas(VWSchemas
    common/Space.fbs
    movement/Move.fbs
    session/Hello.fbs
    session/Welcome.fbs
)
add_library(VW::Schemas ALIAS VWSchemas)
