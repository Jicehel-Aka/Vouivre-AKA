idf_component_register(SRCS "main.cpp"
    INCLUDE_DIRS "." "../components/vouivre"
    REQUIRES gamebuino aka_runtime esp_timer)
# le code du jeu est repris tel quel : ses avertissements ne bloquent pas la compilation
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -w)
