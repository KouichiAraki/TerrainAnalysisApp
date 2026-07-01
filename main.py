import os, subprocess
import tkinter as tk
from tkinter import filedialog, Toplevel, ttk
from tkinter import messagebox

class TerrainAnalysisGui:
    '''
    GUI関連のクラス
    '''
    def __init__(self, root):
        self.root = root
        self.root.title("地形解析")                 # ウィンドウタイトル
        self.exe_path = "./TerrainAnalysis.exe"    # 地形解析プログラムのパス
        self.calc_mode_var = tk.StringVar(value="slope")  # 実行する地形解析

        self.input_tiff_path = ""               # 入力GeoTIFFのファイルパス
        self.output_tiff_path = ""              # 出力GoeTIFFのファイルパス

        self.mesh_size = 1                      # DEMのメッシュサイズ
        self.method_index = 2                   # 傾斜量の計算方法
        self.gaussian_kernel_size = 25          # 平滑化で用いるガウシアンフィルタのカーネルサイズ
        self.gaussian_kernel_sigma = 3          # 平滑化で用いるガウシアンフィルタのシグマ値

        # GUI要素の作成
        self.CreateWidgets()

    def CreateWidgets(self):
        """
        GUIウィジェット（ボタン、ラベル、キャンバスなど）を作成
        """
        #==== ファイル・フォルダ選択
        file_select_frame = tk.Frame(self.root)
        file_select_frame.pack(pady=5, fill="x", anchor="w")
        # 入力GeoTIFF選択ボタン
        self.input_select_button = tk.Button(file_select_frame, text="入力GeoTIFF選択", command=self.SelectInputTiff)
        self.input_select_button.pack(side=tk.LEFT, padx=3)
        # 入力GeoTIFFパスの表示ラベル
        self.input_path_label = tk.Label(file_select_frame, text="入力GeoTIFFを選択してください。", wraplength=400, anchor="w", justify="left")
        self.input_path_label.pack(side=tk.LEFT, padx=3)
        # 出力GeoTIFF選択ボタン
        self.output_select_button = tk.Button(file_select_frame, text="出力GeoTIFF選択", command=self.SelectOutputTiff)
        self.output_select_button.pack(side=tk.LEFT, padx=3)
        # 出力GeoTIFFパスの表示ラベル
        self.output_path_label = tk.Label(file_select_frame, text="出力GeoTIFFのパスをを指定してください。", wraplength=400, anchor="w", justify="left")
        self.output_path_label.pack(side=tk.LEFT, padx=3)

        #==== DEMの設定
        param_mesh_frame = tk.Frame(self.root)
        param_mesh_frame.pack(pady=5, fill="x", anchor="w")
        # DEMのメッシュサイズ
        self.mesh_size_label = tk.Label(param_mesh_frame, text="DEM　メッシュサイズ:")
        self.mesh_size_label.pack(side=tk.LEFT, padx=3)
        self.mesh_size_entry = tk.Entry(param_mesh_frame, width=5)
        self.mesh_size_entry.insert(0, str(self.mesh_size))
        self.mesh_size_entry.pack(side=tk.LEFT, padx=3)

        #==== ラジオボタンで、実行する地形解析を選択
        calc_mode_frame = tk.Frame(self.root)
        calc_mode_frame.pack(pady=5, fill="x", anchor="w")
        self.calc_mode_label = tk.Label(calc_mode_frame, text="実行する地形解析")
        self.calc_mode_label.pack(side=tk.LEFT, padx=3)
        self.calc_mode_slope_radio = tk.Radiobutton(
            calc_mode_frame,
            text="傾斜量",
            variable=self.calc_mode_var,
            value="slope",
            command=self.UpdateCalcModeUI
        )
        self.calc_mode_slope_radio.pack(side=tk.LEFT, padx=3)
        self.calc_mode_smooth_radio = tk.Radiobutton(
            calc_mode_frame,
            text="平滑化",
            variable=self.calc_mode_var,
            value="smooth",
            command=self.UpdateCalcModeUI
        )
        self.calc_mode_smooth_radio.pack(side=tk.LEFT, padx=3)
        self.calc_mode_curvature_radio = tk.Radiobutton(
            calc_mode_frame,
            text="曲率",
            variable=self.calc_mode_var,
            value="curvature",
            command=self.UpdateCalcModeUI
        )
        self.calc_mode_curvature_radio.pack(side=tk.LEFT, padx=3)

        #==== 傾斜量パラメータの設定
        param_slope_frame = tk.Frame(self.root)
        param_slope_frame.pack(pady=5, fill="x", anchor="w")
        # 傾斜量の計算方法を選択
        self.slope_method_label = tk.Label(param_slope_frame, text="傾斜量のパラメータ　計算方法:")
        self.slope_method_label.pack(side=tk.LEFT, padx=3)
        self.slope_method_var = tk.StringVar()
        self.slope_method_combo = ttk.Combobox(
            param_slope_frame,
            textvariable=self.slope_method_var,
            values=["佐藤ら[2015]", "神谷ら[1999]", "土木研究所[2009]", "戸田ら[2018]"],
            state="readonly",
            width=30
        )
        self.slope_method_combo.current(self.method_index)
        self.slope_method_combo.pack(side=tk.LEFT, padx=3)

        #==== 平滑化パラメータの設定
        param_smooth_frame = tk.Frame(self.root)
        param_smooth_frame.pack(pady=5, fill="x", anchor="w")
        # 平滑化で用いるガウシアンフィルタのカーネルサイズ
        self.gaussian_kernel_size_label = tk.Label(param_smooth_frame, text="平滑化のパラメータ　ガウシアンフィルタのカーネルサイズ（奇数）:")
        self.gaussian_kernel_size_label.pack(side=tk.LEFT, padx=3)
        self.gaussian_kernel_size_entry = tk.Entry(param_smooth_frame, width=5)
        self.gaussian_kernel_size_entry.insert(0, str(self.gaussian_kernel_size))
        self.gaussian_kernel_size_entry.pack(side=tk.LEFT, padx=3)
        # 平滑化で用いるガウシアンフィルタのシグマ値
        self.gaussian_kernel_sigma_label = tk.Label(param_smooth_frame, text="シグマ:")
        self.gaussian_kernel_sigma_label.pack(side=tk.LEFT, padx=3)
        self.gaussian_kernel_sigma_entry = tk.Entry(param_smooth_frame, width=5)
        self.gaussian_kernel_sigma_entry.insert(0, str(self.gaussian_kernel_sigma))
        self.gaussian_kernel_sigma_entry.pack(side=tk.LEFT, padx=3)

        #==== 実行開始
        start_analysis_frame = tk.Frame(self.root)
        start_analysis_frame.pack(pady=5, fill="x", anchor="w")
        # GeoTIFF選択ボタン
        self.exec_button = tk.Button(start_analysis_frame, text="実行", command=self.ExeAnalysis)
        self.exec_button.pack(side=tk.LEFT, padx=3)

        # 初期モードに応じて入力状態を反映
        self.UpdateCalcModeUI()

    def UpdateCalcModeUI(self):
        """
        選択中の実行モードに応じて、関連パラメータ入力を有効/無効化
        """
        mode = self.calc_mode_var.get()
        if mode in ("slope"):
            self.slope_method_combo.config(state="readonly")
            self.gaussian_kernel_size_entry.config(state=tk.DISABLED)
            self.gaussian_kernel_sigma_entry.config(state=tk.DISABLED)

        elif mode in ("smooth"):
            self.slope_method_combo.config(state=tk.DISABLED)
            self.gaussian_kernel_size_entry.config(state=tk.NORMAL)
            self.gaussian_kernel_sigma_entry.config(state=tk.NORMAL)

        else: # 曲率
            self.slope_method_combo.config(state=tk.DISABLED)
            self.gaussian_kernel_size_entry.config(state=tk.DISABLED)
            self.gaussian_kernel_sigma_entry.config(state=tk.DISABLED)

    def SelectInputTiff(self):
        """
        ファイルダイアログを開いて入力GeoTIFFファイルを選択し、選択したファイルパスをGUIに表示
        """
        file_path = filedialog.askopenfilename(filetypes=[("GeoTIFFファイル", "*.tif;*.tiff")])
        if file_path:
            self.input_tiff_path = file_path
            self.input_path_label.config(text=f"{file_path}")
            self.exec_button.config(state=tk.NORMAL)

    def SelectOutputTiff(self):
        """
        ファイルダイアログを開いて出力GeoTIFFファイルを選択し、選択したファイルパスをGUIに表示
        """
        file_path = filedialog.asksaveasfilename(
            defaultextension=".tif",
            filetypes=[("GeoTIFFファイル", "*.tif;*.tiff")],
            title="出力GeoTIFFの保存先を選択"
        )
        if file_path:
            self.output_tiff_path = file_path
            self.output_path_label.config(text=f"{file_path}")
            self.exec_button.config(state=tk.NORMAL)

    def ExeAnalysis(self):
        """
        地形解析の実行
        """
        if not os.path.exists(self.exe_path):
            self.path_label.config(text=f"EXEが見つかりません")
            return

        if not self.input_tiff_path or not os.path.exists(self.input_tiff_path):
            self.input_path_label.config(text="入力GeoTIFFを選択してください")
            return

        # DEMのメッシュサイズ
        try:
            self.mesh_size = int(self.mesh_size_entry.get())
        except ValueError:
            self.mesh_size = 1

        # 実行する地形解析を確認
        calc_mode = self.calc_mode_var.get()
        calc_mode_index_map = {
            "slope": 0,
            "smooth": 1,
            "curvature": 2,
        }
        calc_mode_index = calc_mode_index_map.get(calc_mode, 0)
        # print(calc_mode_index)

        if calc_mode in ("slope"):
            # コンボボックスで指定した手法のインデックスを取得
            self.method_index = self.slope_method_combo.current()

        elif calc_mode in ("smooth"):
            # 平滑化で用いるガウシアンフィルタのカーネルサイズ
            try:
                self.gaussian_kernel_size = int(self.gaussian_kernel_size_entry.get())
            except ValueError:
                self.gaussian_kernel_size = 25
            # 平滑化で用いるガウシアンフィルタのシグマ値
            try:
                self.gaussian_kernel_sigma = int(self.gaussian_kernel_sigma_entry.get())
            except ValueError:
                self.gaussian_kernel_sigma = 3

        elif calc_mode in ("curvature"):
            self.method_index = 0

        # 地形解析プログラムの実行
        args = [
            self.exe_path,
            self.input_tiff_path,
            self.output_tiff_path,
            str(calc_mode_index),
            str(self.method_index),
            str(self.mesh_size),
            str(self.gaussian_kernel_size),
            str(self.gaussian_kernel_sigma),
        ]
        print(args)

        try:
            subprocess.run(args, check=True)
            messagebox.showinfo("完了", "完了しました。")
        except subprocess.CalledProcessError as e:
            messagebox.showinfo("エラー", f"EXE実行エラー: {e}")
            return
        except Exception as e:
            messagebox.showinfo("エラー", f"実行失敗: {e}")
            return

    # def ShowSplashScreen(self):
    #     """
    #     アプリケーション起動時にスプラッシュスクリーンを表示します。
    #     """
    #     from PIL import Image, ImageTk

    #     splash = Toplevel(self.root)
    #     splash.title("Loading...")
    #     splash.geometry("1408x768")
    #     image = Image.open("splash.png")  # JPEG画像を読み込む
    #     # image = image.resize((int(image.width * (300 / image.height)), 300))  # アスペクト比を維持
    #     splash_image = ImageTk.PhotoImage(image)  # Tkinter用に変換
    #     splash_image_label = tk.Label(splash, image=splash_image)
    #     splash_image_label.image = splash_image  # 参照を保持
    #     splash_image_label.pack()
    #     splash.update()
    #     # スプラッシュを常に最前面に表示
    #     splash.attributes('-topmost', True)  # スプラッシュを常に最前面に表示
    #     # スプラッシュを数秒間表示
    #     self.root.after(5000, splash.destroy)

#-----------------------------------------------
if __name__ == "__main__":
    '''
    エントリーポイント
    '''
    root = tk.Tk()
    app = TerrainAnalysisGui(root)
    # app.ShowSplashScreen()
    root.mainloop()
