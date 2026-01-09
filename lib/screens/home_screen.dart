import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import 'package:intl/intl.dart';
import '../providers/sensor_provider.dart';
import '../widgets/sensor_card.dart';
import '../widgets/preset_selector.dart';

class HomeScreen extends StatefulWidget {
  const HomeScreen({Key? key}) : super(key: key);

  @override
  State<HomeScreen> createState() => _HomeScreenState();
}

class _HomeScreenState extends State<HomeScreen> {
  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addPostFrameCallback((_) {
      final provider = Provider.of<SensorProvider>(context, listen: false);
      provider.subscribeToSensorData();
      provider.fetchLatestSensorData();
      provider.fetchPresets();
    });
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      body: Container(
        decoration: BoxDecoration(
          gradient: LinearGradient(
            begin: Alignment.topCenter,
            end: Alignment.bottomCenter,
            colors: [
              Colors.green[100]!,
              Colors.green[50]!,
            ],
          ),
        ),
        child: SafeArea(
          child: Consumer<SensorProvider>(
            builder: (context, provider, child) {
              if (provider.isLoading && provider.latestSensorData == null) {
                return const Center(child: CircularProgressIndicator());
              }

              final sensorData = provider.latestSensorData;
              final preset = provider.currentPreset;

              return SingleChildScrollView(
                child: Padding(
                  padding: const EdgeInsets.all(16.0),
                  child: Column(
                    children: [
                      _buildHeader(),
                      const SizedBox(height: 24),
                      
                      Icon(
                        Icons.eco,
                        size: 80,
                        color: Colors.green[700],
                      ),
                      const SizedBox(height: 16),
                      
                      Text(
                        'Good Afternoon Bro!',
                        style: TextStyle(
                          fontSize: 24,
                          fontWeight: FontWeight.bold,
                          color: Colors.green[900],
                        ),
                      ),
                      const SizedBox(height: 8),
                      
                      Row(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: [
                          Icon(Icons.wifi, color: Colors.green[700], size: 16),
                          const SizedBox(width: 4),
                          Text(
                            'Connected',
                            style: TextStyle(color: Colors.green[700]),
                          ),
                        ],
                      ),
                      Text(
                        DateFormat('dd MMM yyyy - HH:mm:ss').format(DateTime.now()) + ' WIB',
                        style: TextStyle(color: Colors.green[700], fontSize: 12),
                      ),
                      const SizedBox(height: 24),
                      
                      Row(
                        children: [
                          Expanded(
                            child: SensorCard(
                              icon: Icons.thermostat,
                              value: sensorData?.temperature.toStringAsFixed(1) ?? '--',
                              unit: '°C',
                              label: 'Temperature',
                              isOptimal: _isTemperatureOptimal(
                                sensorData?.temperature,
                                preset?.tempOptimal,
                              ),
                            ),
                          ),
                          const SizedBox(width: 12),
                          Expanded(
                            child: SensorCard(
                              icon: Icons.water_drop,
                              value: sensorData?.humidity.toStringAsFixed(1) ?? '--',
                              unit: '%RH',
                              label: 'Humidity',
                              isOptimal: _isHumidityOptimal(
                                sensorData?.humidity,
                                preset?.humidityOptimal,
                              ),
                            ),
                          ),
                        ],
                      ),
                      const SizedBox(height: 24),
                      
                      Row(
                        children: [
                          Icon(Icons.flash_on, color: Colors.green[700]),
                          const SizedBox(width: 8),
                          Text(
                            'Realtime Sensors',
                            style: TextStyle(
                              fontSize: 16,
                              fontWeight: FontWeight.bold,
                              color: Colors.green[900],
                            ),
                          ),
                        ],
                      ),
                      const SizedBox(height: 16),
                      
                      if (preset != null)
                        PresetSelector(
                          preset: preset,
                          onPresetChanged: () => _showPresetDialog(context, provider),
                        ),
                      const SizedBox(height: 24),
                      
                      Row(
                        children: [
                          Expanded(
                            child: _buildPumpButton(
                              'Nutrition Pump',
                              Icons.science,
                              () => provider.controlPump('nutrition', true),
                            ),
                          ),
                          const SizedBox(width: 12),
                          Expanded(
                            child: _buildPumpButton(
                              'pH Pump',
                              Icons.water,
                              () => provider.controlPump('ph', true),
                            ),
                          ),
                        ],
                      ),
                      const SizedBox(height: 24),
                      
                      if (provider.errorMessage != null)
                        Container(
                          padding: const EdgeInsets.all(12),
                          decoration: BoxDecoration(
                            color: Colors.red[100],
                            borderRadius: BorderRadius.circular(8),
                          ),
                          child: Text(
                            provider.errorMessage!,
                            style: TextStyle(color: Colors.red[900]),
                          ),
                        ),
                    ],
                  ),
                ),
              );
            },
          ),
        ),
      ),
    );
  }

  Widget _buildHeader() {
    return Row(
      mainAxisAlignment: MainAxisAlignment.center,
      children: [
        Icon(Icons.eco, color: Colors.green[700], size: 32),
        const SizedBox(width: 8),
        Column(
          children: [
            Text(
              'Hydroponik v1.0',
              style: TextStyle(
                fontSize: 20,
                fontWeight: FontWeight.bold,
                color: Colors.green[900],
              ),
            ),
            Text(
              'By Imron',
              style: TextStyle(
                fontSize: 12,
                color: Colors.green[700],
              ),
            ),
          ],
        ),
      ],
    );
  }

  Widget _buildPumpButton(String label, IconData icon, VoidCallback onPressed) {
    return ElevatedButton.icon(
      onPressed: onPressed,
      icon: Icon(icon, size: 20),
      label: Text(
        label,
        textAlign: TextAlign.center,
        style: const TextStyle(fontSize: 12),
      ),
      style: ElevatedButton.styleFrom(
        backgroundColor: Colors.green[600],
        foregroundColor: Colors.white,
        padding: const EdgeInsets.symmetric(vertical: 16),
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(12),
        ),
      ),
    );
  }

  bool _isTemperatureOptimal(double? temp, double? optimal) {
    if (temp == null || optimal == null) return false;
    return (temp - optimal).abs() <= 5;
  }

  bool _isHumidityOptimal(double? humidity, double? optimal) {
    if (humidity == null || optimal == null) return false;
    return (humidity - optimal).abs() <= 10;
  }

  void _showPresetDialog(BuildContext context, SensorProvider provider) {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Select Plant Preset'),
        content: SizedBox(
          width: double.maxFinite,
          child: ListView.builder(
            shrinkWrap: true,
            itemCount: provider.presets.length,
            itemBuilder: (context, index) {
              final preset = provider.presets[index];
              return ListTile(
                title: Text(preset.plantName),
                subtitle: Text('pH: ${preset.phMin}-${preset.phMax} | TDS: ${preset.tdsMin}-${preset.tdsMax}'),
                onTap: () {
                  provider.updateCurrentPreset(preset);
                  Navigator.pop(context);
                },
              );
            },
          ),
        ),
      ),
    );
  }
}