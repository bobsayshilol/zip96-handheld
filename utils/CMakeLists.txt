# Make the library
add_library(utils INTERFACE)

# Give access to our public includes.
target_include_directories(utils INTERFACE include)

