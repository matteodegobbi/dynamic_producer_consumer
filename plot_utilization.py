import matplotlib.pyplot as plt
import pandas as pd

# Load data
df = pd.read_csv("buff_util.csv")

# plot buffer utilization percentage
plt.figure(figsize=(10, 4))
plt.plot(df['percent'], label='Buffer Percent Utilization', color='blue')
plt.title('Buffer Percent Utilization')
plt.xlabel('Time')
plt.ylabel('Percent')
plt.grid(True)
plt.legend()
plt.tight_layout()

# plot producer delay
plt.figure(figsize=(10, 4))
plt.plot(df['delay'], label='Delay', color='green')
plt.title('Producer Delay Over Time')
plt.xlabel('Time')
plt.ylabel('Delay (ms)')
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.show()
