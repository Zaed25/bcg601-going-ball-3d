import wave
import struct
import math
import os

def generate_wav(filename, duration, frequency, vol=0.5, wave_type='sine', pitch_bend=0.0):
    sample_rate = 44100
    n_samples = int(sample_rate * duration)
    
    with wave.open(filename, 'w') as w:
        w.setnchannels(1) # mono
        w.setsampwidth(2) # 2 bytes
        w.setframerate(sample_rate)
        
        for i in range(n_samples):
            t = float(i) / sample_rate
            current_freq = frequency + (pitch_bend * t * sample_rate)
            
            if wave_type == 'sine':
                val = math.sin(2.0 * math.pi * current_freq * t)
            elif wave_type == 'square':
                val = 1.0 if math.sin(2.0 * math.pi * current_freq * t) > 0 else -1.0
            elif wave_type == 'noise':
                import random
                val = random.uniform(-1.0, 1.0)
            
            # Apply a simple envelope (fade out)
            envelope = 1.0 - (t / duration)
            sample = int(val * vol * envelope * 32767.0)
            
            # Clamp
            sample = max(-32768, min(32767, sample))
            w.writeframes(struct.pack('<h', sample))

os.makedirs('assets/audio', exist_ok=True)

# Coin: high pitched square wave that bends up
generate_wav('assets/audio/coin.wav', duration=0.3, frequency=800, vol=0.3, wave_type='square', pitch_bend=1000)

# Hit: low noise that fades quickly
generate_wav('assets/audio/hit.wav', duration=0.4, frequency=100, vol=0.5, wave_type='noise')

# Game Over: descending sine wave
generate_wav('assets/audio/gameover.wav', duration=1.5, frequency=400, vol=0.4, wave_type='sine', pitch_bend=-150)

# BGM (placeholder): We'll generate a simple repeating tune
# Just 4 seconds of a chord progression that can loop
with wave.open('assets/audio/bgm.wav', 'w') as w:
    sample_rate = 44100
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(sample_rate)
    
    notes = [261.63, 329.63, 392.00, 523.25] # C, E, G, C
    note_duration = 0.5
    vol = 0.2
    
    for _ in range(4): # Loop 4 times
        for note in notes:
            n_samples = int(sample_rate * note_duration)
            for i in range(n_samples):
                t = float(i) / sample_rate
                val = math.sin(2.0 * math.pi * note * t)
                envelope = 1.0 if t < (note_duration - 0.05) else (note_duration - t) / 0.05
                sample = int(val * vol * envelope * 32767.0)
                w.writeframes(struct.pack('<h', sample))

print("Placeholder audio files generated successfully in assets/audio/")
