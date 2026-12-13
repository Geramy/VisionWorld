include(FetchContent)

# English words and how bad they are. MIT licence, copyright 2021 David Sojevic.
FetchContent_Declare(
    profanity_list
    URL https://raw.githubusercontent.com/dsojevic/profanity-list/c27924319aa9bd6f917e3782b4f4b6604a50b652/en.json
    URL_HASH SHA256=bcf8bfc09dd3f7480972cb041a4cba291a6ff16a6fbf29022d5d679e3c39502c
    DOWNLOAD_NO_EXTRACT TRUE
)
FetchContent_MakeAvailable(profanity_list)
set(VW_RUDE_WORDS "${profanity_list_SOURCE_DIR}/en.json")
