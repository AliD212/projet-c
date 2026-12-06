find_package(Doxygen)
find_package(Sphinx)

set(DOCS_SOURCE "${GRADES_ROOT}/docs")

if(DOXYGEN_FOUND AND SPHINX_FOUND)
  # Doxygen extracts the comments of the headers (XML), Sphinx builds the web
  # site (breathe displays the XML).
  add_custom_target(docs
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/doxygen
    COMMAND ${CMAKE_COMMAND} -E env DOXYGEN_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/doxygen
            ${DOXYGEN_EXECUTABLE} ${GRADES_SRC}/Doxyfile
    COMMAND ${CMAKE_COMMAND} -E env DOXYGEN_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/doxygen
            ${SPHINX_EXECUTABLE} -b html -q -d ${CMAKE_CURRENT_BINARY_DIR}/doctrees
            ${DOCS_SOURCE} ${CMAKE_CURRENT_BINARY_DIR}/html
    WORKING_DIRECTORY ${GRADES_SRC}
    COMMENT "Generating the documentation (Doxygen + Sphinx) in ${CMAKE_CURRENT_BINARY_DIR}/html"
    VERBATIM
  )
  install(
    DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/html/
    DESTINATION share/doc/grades
    COMPONENT "Documentation"
    OPTIONAL
  )
else()
  add_custom_target(docs
    COMMAND ${CMAKE_COMMAND} -E echo "Cannot build the documentation: Doxygen and Sphinx are required."
    COMMAND ${CMAKE_COMMAND} -E echo "Install them, for example: apt install doxygen && pip install -r ${DOCS_SOURCE}/requirements.txt"
    COMMAND ${CMAKE_COMMAND} -E false
    VERBATIM
  )
endif()
