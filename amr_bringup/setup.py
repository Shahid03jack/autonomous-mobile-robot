from setuptools import find_packages, setup

package_name = 'amr_bringup'

setup(
    name=package_name,
    version='0.0.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages',
            ['resource/amr_bringup']),
        ('share/amr_bringup', ['package.xml']),
        ('share/amr_bringup/config',
            ['config/controllers.yaml',
             'config/slam.yaml',
             'config/amcl.yaml',
             'config/nav2_params.yaml']),
        ('share/amr_bringup/worlds',
            ['worlds/amr_world.sdf']),
        ('share/amr_bringup/launch',
            ['launch/display.launch.py',
            'launch/gazebo.launch.py',
            'launch/spawn_amr.launch.py',
            'launch/slam.launch.py',
            'launch/localization.launch.py',
            'launch/navigation.launch.py',]),
        ('share/amr_bringup/maps',
            ['maps/office_map.pgm',
             'maps/office_map.yaml']),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='shahid',
    maintainer_email='shahid@todo.todo',
    description='TODO: Package description',
    license='TODO: License declaration',
    extras_require={
        'test': [
            'pytest',
        ],
    },
    entry_points={
        'console_scripts': [
        ],
    },
)
