idf_component_register(
    SRCS "main.cpp" "LedStripHal.cpp" "DisplayTask.cpp" "GenerateTask.cpp" "NvsStore.cpp" "RemoteReceiver.cpp" "MathLUT.cpp" "LorenzAttractor.cpp" "ReactionDiffusion.cpp" "Colorizer.cpp" "Plasma.cpp" "ElementaryCA.cpp" "DomainWarpNoise.cpp" "JuliaOrbitTrap.cpp" "Kuramoto.cpp" "WaveRipple.cpp" "Particles.cpp" "GrayScott.cpp" "FitzHughNagumo.cpp" "Physarum.cpp" "Lenia.cpp" "NeuralCA.cpp" "Orchestrator.cpp" "SceneStore.cpp" "GeoKit.cpp" "PassThroughMixers.cpp" "Colliders.cpp" "NewtonsCradle.cpp" "Billiards.cpp" "GravityWells.cpp" "MagneticPoles.cpp" "MoireCombs.cpp" "SquareInterference.cpp" "KinematicPartitions.cpp" "Mondrian.cpp" "TetrisGravity.cpp" "ChevronMarchers.cpp"
    INCLUDE_DIRS "."
    REQUIRES freertos esp_timer nvs_flash esp_wifi esp_netif esp_event led_strip
)
