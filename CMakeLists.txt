cmake_minimum_required(VERSION 3.0)
project(performance-PET)
set(ROOT_DIR /home/granado/Applications/root/root-6.26/install)
# Locate ROOT and define a variable for the include directory
find_package(ROOT REQUIRED COMPONENTS MathCore Hist Tree)
message(STATUS "ROOT libraries: ${ROOT_LIBRARIES}")
include_directories(${ROOT_INCLUDE_DIRS})

link_directories(/home/granado/Applications/root/root-6.26/install/lib)
add_executable(Sensitivity	Sensitivity.cxx)
add_executable(NECR		NECR.cxx)
add_executable(Comparison       Comparison.cxx)
add_executable(first_analysis 	first_analysis.cxx)
add_executable(new_Sensitivity 	new_Sensitivity.cxx)
add_executable(CTR             	CTR.cxx)
add_executable(test_DOI		test_DOI.cxx)

# Link against ROOT libraries
target_link_libraries(Sensitivity ${ROOT_LIBRARIES})
target_link_libraries(Comparison ${ROOT_LIBRARIES})
target_link_libraries(NECR ${ROOT_LIBRARIES})
target_link_libraries(first_analysis ${ROOT_LIBRARIES})
target_link_libraries(new_Sensitivity ${ROOT_LIBRARIES})
target_link_libraries(CTR ${ROOT_LIBRARIES})
target_link_libraries(test_DOI ${ROOT_LIBRARIES})
list(APPEND CMAKE_PREFIX_PATH $ENV{ROOTSYS})



