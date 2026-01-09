import 'package:flutter/material.dart';
import '../models/plant_preset.dart';

class PresetSelector extends StatelessWidget {
  final PlantPreset preset;
  final VoidCallback onPresetChanged;

  const PresetSelector({
    Key? key,
    required this.preset,
    required this.onPresetChanged,
  }) : super(key: key);

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: Colors.white.withOpacity(0.8),
        borderRadius: BorderRadius.circular(16),
        boxShadow: [
          BoxShadow(
            color: Colors.green.withOpacity(0.1),
            blurRadius: 10,
            offset: const Offset(0, 4),
          ),
        ],
      ),
      child: Column(
        children: [
          Row(
            children: [
              Icon(Icons.menu, color: Colors.green[700]),
              const SizedBox(width: 8),
              Text(
                'Presets',
                style: TextStyle(
                  fontSize: 14,
                  fontWeight: FontWeight.bold,
                  color: Colors.green[900],
                ),
              ),
            ],
          ),
          const SizedBox(height: 16),
          Row(
            children: [
              IconButton(
                onPressed: onPresetChanged,
                icon: Icon(Icons.chevron_left, color: Colors.green[700]),
              ),
              Expanded(
                child: Column(
                  children: [
                    Text(
                      preset.plantName,
                      style: TextStyle(
                        fontSize: 18,
                        fontWeight: FontWeight.bold,
                        color: Colors.green[900],
                      ),
                    ),
                    const SizedBox(height: 4),
                    Text(
                      '${preset.phMin} - ${preset.phMax}',
                      style: TextStyle(
                        fontSize: 14,
                        color: Colors.green[700],
                      ),
                    ),
                    Text(
                      '${preset.tdsMin} - ${preset.tdsMax} PPM',
                      style: TextStyle(
                        fontSize: 12,
                        color: Colors.green[600],
                      ),
                    ),
                  ],
                ),
              ),
              IconButton(
                onPressed: onPresetChanged,
                icon: Icon(Icons.chevron_right, color: Colors.green[700]),
              ),
            ],
          ),
          const SizedBox(height: 12),
          ElevatedButton(
            onPressed: () {
              // Set preset logic handled in parent
            },
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.green[600],
              shape: RoundedRectangleBorder(
                borderRadius: BorderRadius.circular(8),
              ),
            ),
            child: const Text('Set !'),
          ),
        ],
      ),
    );
  }
}