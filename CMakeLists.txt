cmake_minimum_required(VERSION 3.16)

# Set component locations: 
# - components/ (Local)
# - managed_components/ (IDF Component Manager)
# - extra/ (Optional)
set(EXTRA_COMPONENT_DIRS "components")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(SmartWallClock)
