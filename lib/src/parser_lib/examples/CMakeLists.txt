add_library(
	ParserLibExamples
	expression_parser.cpp
)
add_library(ParserLib::Examples ALIAS ParserLibExamples)
target_link_libraries(ParserLibExamples PUBLIC ParserLib::ParserLib)
