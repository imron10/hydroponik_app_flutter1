import 'package:flutter/material.dart';
import 'package:supabase_flutter/supabase_flutter.dart';
import '../models/sensor_data.dart';
import '../models/plant_preset.dart';

class SensorProvider with ChangeNotifier {
  final _supabase = Supabase.instance.client;
  
  SensorData? _latestSensorData;
  List<PlantPreset> _presets = [];
  PlantPreset? _currentPreset;
  bool _isLoading = false;
  String? _errorMessage;
  
  // Getters
  SensorData? get latestSensorData => _latestSensorData;
  List<PlantPreset> get presets => _presets;
  PlantPreset? get currentPreset => _currentPreset;
  bool get isLoading => _isLoading;
  String? get errorMessage => _errorMessage;

  // Subscribe to realtime sensor updates
  void subscribeToSensorData() {
    _supabase
        .channel('sensor_data_changes')
        .onPostgresChanges(
          event: PostgresChangeEvent.insert,
          schema: 'public',
          table: 'sensor_data',
          callback: (payload) {
            _latestSensorData = SensorData.fromJson(payload.newRecord);
            notifyListeners();
          },
        )
        .subscribe();
  }

  // Fetch latest sensor data
  Future<void> fetchLatestSensorData() async {
    try {
      _isLoading = true;
      _errorMessage = null;
      notifyListeners();
      
      final response = await _supabase
          .from('sensor_data')
          .select()
          .order('created_at', ascending: false)
          .limit(1)
          .single();
      
      _latestSensorData = SensorData.fromJson(response);
    } catch (e) {
      _errorMessage = 'Error fetching sensor data: $e';
      print(_errorMessage);
    } finally {
      _isLoading = false;
      notifyListeners();
    }
  }

  // Fetch plant presets
  Future<void> fetchPresets() async {
    try {
      final response = await _supabase.from('plant_presets').select();
      _presets = (response as List)
          .map((json) => PlantPreset.fromJson(json))
          .toList();
      
      // Load current preset
      final configResponse = await _supabase
          .from('system_config')
          .select()
          .eq('config_name', 'current_preset')
          .single();
      
      String currentPresetName = configResponse['config_value'];
      _currentPreset = _presets.firstWhere(
        (preset) => preset.plantName == currentPresetName,
      );
      
      notifyListeners();
    } catch (e) {
      _errorMessage = 'Error fetching presets: $e';
      print(_errorMessage);
    }
  }

  // Update current preset
  Future<void> updateCurrentPreset(PlantPreset preset) async {
    try {
      await _supabase
          .from('system_config')
          .update({
            'config_value': preset.plantName,
            'updated_at': DateTime.now().toIso8601String(),
          })
          .eq('config_name', 'current_preset');
      
      await _supabase
          .from('system_config')
          .update({
            'config_value': '${preset.tdsMin}-${preset.tdsMax}',
          })
          .eq('config_name', 'tds_applied');
      
      await _supabase
          .from('system_config')
          .update({
            'config_value': '${preset.phMin}-${preset.phMax}',
          })
          .eq('config_name', 'ph_applied');
      
      _currentPreset = preset;
      notifyListeners();
    } catch (e) {
      _errorMessage = 'Error updating preset: $e';
      print(_errorMessage);
    }
  }

  // Control pump
  Future<void> controlPump(String pumpType, bool turnOn) async {
    try {
      await _supabase
          .from('system_config')
          .update({
            'config_value': turnOn ? 'on' : 'off',
            'updated_at': DateTime.now().toIso8601String(),
          })
          .eq('config_name', 'pump_${pumpType}_state');
      
      // Log pump action
      await _supabase.from('pump_logs').insert({
        'pump_type': pumpType,
        'action': turnOn ? 'on' : 'off',
        'duration': 0,
      });
      
      notifyListeners();
    } catch (e) {
      _errorMessage = 'Error controlling pump: $e';
      print(_errorMessage);
    }
  }

  @override
  void dispose() {
    _supabase.removeAllChannels();
    super.dispose();
  }
}