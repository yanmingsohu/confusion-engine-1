
set(coreSrc 
  core/fs.cc
  core/screen.cc
  core/frame.cc
  core/game.cc
  core/resource.cc
  core/singleton.cc
  core/helper.cc
  core/gobj.cc
  core/log.cc
  core/version.cc
  core/input.cc

  core/primitive/primitive_builder.cc
  core/primitive/primitive.cc
  core/primitive/material.cc

  core/gui/guio.cc
  
  core/bus/bus.cc
  core/bus/file_loader.cc
  core/bus/game_object.cc
  core/bus/graph.cc
  core/bus/script_work.cc

  core/script/script.cc
  core/script/game_object.cc
  core/script/misc.cc
  core/script/screen.cc
  core/script/script-libcommon.cc
  core/script/vec.cc
  core/script/ref.cc
  core/script/interface_def.cc
  core/script/math.cc
  core/script/material.cc
  core/script/enum_helper.cc
  core/script/api_writer.cc
  core/script/input.cc
)

if(APPLE)
  set(coreSrc ${coreSrc}
    core/backendHelper.mm)
endif()