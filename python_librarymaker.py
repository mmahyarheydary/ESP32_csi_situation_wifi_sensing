import pandas as pd
import numpy as np

def get_temporal_variance(df, window_size=8):
    csi_raw = df.iloc[:, 3:].values.astype(float)
    num_packets, num_cols = csi_raw.shape
    num_subcarriers = num_cols // 2
    
    mags = np.zeros((num_packets, num_subcarriers))
    for p in range(num_packets):
        for s in range(num_subcarriers):
            r = csi_raw[p, s*2]
            img = csi_raw[p, s*2 + 1]
            mags[p, s] = np.sqrt(r**2 + img**2)
            
    windowed_vars = []
    for i in range(0, num_packets - window_size):
        win = mags[i:i+window_size, :]
        win_var = np.mean(np.var(win, axis=0))
        windowed_vars.append(win_var)
        
    return np.mean(windowed_vars), np.std(windowed_vars)

# بارگذاری فایل‌ها
df_standing = pd.read_csv('csi_standing.csv')
df_walking = pd.read_csv('csi_walking.csv')

# محاسبه واریانس زمانی با پنجره 8 پکتی
mean_standing, std_standing = get_temporal_variance(df_standing, window_size=8)
mean_walking, std_walking = get_temporal_variance(df_walking, window_size=8)

# مرز تصمیم‌گیری کالیبره‌شده
decision_boundary = (mean_standing + mean_walking) / 2.0

# تولید فایل CSI_Classifiers.h
with open("CSI_Classifiers.h", "w", encoding="utf-8") as f:
    f.write("#ifndef CSI_CLASSIFIERS_H\n")
    f.write("#define CSI_CLASSIFIERS_H\n\n")
    f.write(f"const float MODEL_STANDING_MEAN = {mean_standing:.2f}f;\n")
    f.write(f"const float MODEL_WALKING_MEAN  = {mean_walking:.2f}f;\n")
    f.write(f"const float MODEL_DECISION_BOUND = {decision_boundary:.2f}f;\n\n")
    f.write("#endif // CSI_CLASSIFIERS_H\n")

print(f"✅ فایل CSI_Classifiers.h آماده شد. مرز تصمیم‌گیری: {decision_boundary:.2f}")