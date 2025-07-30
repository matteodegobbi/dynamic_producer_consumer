import matplotlib.pyplot as plt
import pandas as pd
import os

def backup_file(filename):
    if os.path.exists(filename):
        old_name = "old_" + filename
        if os.path.exists(old_name):
            os.remove(old_name)
        os.rename(filename, old_name)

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
backup_file("percent_utilization.png")
plt.savefig("percent_utilization.png")

# plot producer delay
plt.figure(figsize=(10, 4))
plt.plot(df['delay'], label='Delay', color='green')
plt.title('Producer Delay Over Time')
plt.xlabel('Time')
plt.ylabel('Delay (us)')
plt.grid(True)
plt.legend()
plt.tight_layout()
backup_file("prod_delay.png")
plt.savefig("prod_delay.png")
plt.show()
