idf_component_register(
    SRCS "opendroneid.c"
    INCLUDE_DIRS "include"
)

target_compile_definitions(${COMPONENT_LIB} PUBLIC
    ODID_AUTH_MAX_PAGES=1
    ODID_BASIC_ID_MAX_MESSAGES=1
    ODID_DISABLE_PRINTF
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-address-of-packed-member)
