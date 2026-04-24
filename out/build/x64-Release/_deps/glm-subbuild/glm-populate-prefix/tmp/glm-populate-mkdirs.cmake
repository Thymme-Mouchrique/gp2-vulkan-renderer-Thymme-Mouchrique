# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-src")
  file(MAKE_DIRECTORY "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-src")
endif()
file(MAKE_DIRECTORY
  "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-build"
  "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-subbuild/glm-populate-prefix"
  "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-subbuild/glm-populate-prefix/tmp"
  "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-subbuild/glm-populate-prefix/src/glm-populate-stamp"
  "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-subbuild/glm-populate-prefix/src"
  "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-subbuild/glm-populate-prefix/src/glm-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-subbuild/glm-populate-prefix/src/glm-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/Thymme/Desktop/school/jaar 2,5/Semester 2/GP2/Proj/gp2-vulkan-renderer-Thymme-Mouchrique/out/build/x64-Release/_deps/glm-subbuild/glm-populate-prefix/src/glm-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
