add_executable(zzinspect EXCLUDE_FROM_ALL main.cpp ../lib/designer/ai/auaiexport.cpp ../lib/designer/ai/auaiimport.cpp ../lib/designer/ai/auaiedit.cpp ../lib/designer/ai/auaiopening.cpp ../lib/designer/ai/auaianimate.cpp ../lib/designer/ai/auaidesigner.cpp)
target_include_directories(zzinspect PRIVATE ../lib/designer/ai)
target_link_libraries(zzinspect PRIVATE -Wl,--start-group AuClient AuLoginClient AuMail AuData AuClient AuAtom AuGlobal AuUtil AuMath AuGL AuStoryRes AuOldShip AuGlobal AuUtil -Wl,--end-group)
