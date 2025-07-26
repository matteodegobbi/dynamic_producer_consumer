import matplotlib.pyplot as plt
import pandas as pd

# Load data
df = pd.read_csv("buff_util.csv")

# Plot 'percent' column
plt.figure(figsize=(10, 4))
plt.plot(df['percent'], label='Percent Utilization', color='blue')
plt.title('Buffer Percent Utilization')
plt.xlabel('Time')
plt.ylabel('Percent')
plt.grid(True)
plt.legend()
plt.tight_layout()

# Plot 'delay' column
plt.figure(figsize=(10, 4))
plt.plot(df['delay'], label='Delay', color='green')
plt.title('Buffer Delay Over Time')
plt.xlabel('Time')
plt.ylabel('Delay (ms)')
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.show()
